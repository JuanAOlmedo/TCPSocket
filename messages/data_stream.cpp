#include "./data_stream.h"
#include <chrono>
#include <iostream>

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

void DataStream::remove_first(unsigned max_bytes) {
	unique_lock lock(mtx);
	if (empty)
		return;

	unsigned base = blocks.front().first,
			 size = blocks.front().second;

	if (size <= max_bytes) {
		blocks.pop_front();
		blocks.push_front({base + size, 0});

		if (blocks.size() == 1) {
			empty = true;
			lock.unlock();
			empty_cv.notify_all();
		}
	} else {
		blocks.pop_front();
		blocks.push_front({base + max_bytes, size - max_bytes});
	}
}


void DataStream::remove_until(unsigned seq_num) {
	unique_lock lock(mtx);

	if (seq_num <= blocks.front().first)
		return;

	unsigned max_bytes = seq_num - blocks.front().first;
	lock.unlock();

	remove_first(max_bytes);
}

pair<unsigned, vector<uint8_t>> DataStream::read_first(unsigned max_bytes) {
	unique_lock lock(mtx);

	if (empty) 
		return {0, {}};

	unsigned base = blocks.front().first,
			 size = blocks.front().second;

	if (size < max_bytes)
		max_bytes = size;

	vector<uint8_t> vec(stream.begin() + base, stream.begin() + base + max_bytes);
	return {base, vec};
}

void DataStream::write(unsigned seq_num, const vector<uint8_t> &bytes) {
	unique_lock lock(mtx);

	for (unsigned i = seq_num; i < seq_num + bytes.size(); i++)
		stream[i] = bytes[i - seq_num];

	auto it = blocks.begin();
	while (it != blocks.end() && it->first < seq_num)
		it++;

	if (it != blocks.begin()) {
		auto prev = std::prev(it);

		if (seq_num <= prev->first + prev->second
			&& prev->first + prev->second < seq_num + bytes.size()) {
			prev->second = seq_num + bytes.size() - prev->first;
		} else
			blocks.insert(it, pair(seq_num, bytes.size()));

		prev = std::prev(it);

	 	if (it != blocks.end() && it->first <= seq_num + bytes.size()) {
	 		prev->second = it->first + it->second - prev->first;
	 		blocks.erase(it);
	 	}
	} else if (it->first + it->second < seq_num + bytes.size())
		it->second = seq_num + bytes.size() - it->first;

 	if (empty) {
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
