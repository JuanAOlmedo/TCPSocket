#include "./data_stream.h"
#include <chrono>
#include <iostream>
#include <algorithm>

using namespace std;

DataStream::DataStream(unsigned base) {
	blocks.push_front({base, 0});
	empty = true;
}

void DataStream::wait_for_data() {
	unique_lock lock(mtx);

	if (empty)
		empty_cv.wait(lock, [this]{ return !this->empty; });
}

void DataStream::wait_for_empty(unsigned time) {
	chrono::milliseconds ms{time};
	unique_lock lock(mtx);

	if (!empty)
		empty_cv.wait_for(lock, ms, [this]{ return this->empty; });
}

unsigned DataStream::remove_first(unsigned max_bytes) {
	unique_lock lock(mtx);
	if (empty)
		return 0;

	auto [base, size] = blocks.front();

	if (size <= max_bytes) {
		blocks.pop_front();
		blocks.push_front({base + size, 0});

		if (blocks.size() == 1) {
			empty = true;
			lock.unlock();
			empty_cv.notify_all();
		}

		return size;
	} else {
		blocks.pop_front();
		blocks.push_front({base + max_bytes, size - max_bytes});

		return max_bytes;
	}
}


unsigned DataStream::remove_until(unsigned seq_num) {
	unique_lock lock(mtx);

	if (seq_num <= blocks.front().first)
		return 0;

	unsigned max_bytes = seq_num - blocks.front().first;
	lock.unlock();

	return remove_first(max_bytes);
}

pair<unsigned, vector<uint8_t>> DataStream::read_first(unsigned max_bytes) {
	unique_lock lock(mtx);

	if (empty) 
		return {0, {}};

	auto [base, size] = blocks.front();

	if (size < max_bytes)
		max_bytes = size;

	return {base, {stream.begin() + base, stream.begin() + base + max_bytes}};
}

void DataStream::insert_block(unsigned seq, unsigned size) {
    if (size == 0)
    	return;

    unsigned start = seq,
    		 end = seq + size;

    auto it = blocks.begin();

    while (it != blocks.end() && it->first + it->second < start)
        it++;

    while (it != blocks.end() && it->first <= end) {
        start = min(start, it->first);
        end = max(end, it->first + it->second);
        it = blocks.erase(it);
    }

    blocks.insert(it, {start, end - start});
}

void DataStream::write(unsigned seq_num, const vector<uint8_t> &bytes) {
	unique_lock lock(mtx);

	for (unsigned i = seq_num; i < seq_num + bytes.size(); i++)
		stream[i] = bytes[i - seq_num];

	insert_block(seq_num, bytes.size());

 	if (empty && bytes.size() > 0) {
		empty = false;
		lock.unlock();
		empty_cv.notify_all();
	}
}

unsigned DataStream::write(const vector<uint8_t> &bytes) {
	unique_lock lock(mtx);

	unsigned base = blocks.front().first,
			 size = blocks.front().second;

	lock.unlock();

	write(base + size, bytes);
	return base + size;
}

unsigned DataStream::get_base() {
	unique_lock lock(mtx);

	return blocks.front().first;
}

unsigned DataStream::get_expected_seq_num() {
	unique_lock lock(mtx);

	return blocks.front().first + blocks.front().second;
}
