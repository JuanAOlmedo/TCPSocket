#include "./data_stream.h"
#include <chrono>
#include <iostream>

using namespace std;

DataStream::DataStream(unsigned base) {
	this->base = base;
}

void DataStream::wait_for_data() {
	data.acquire();
}

void DataStream::wait_for_removal(unsigned time) {
	chrono::milliseconds ms{time};
	ack.try_acquire_for(ms);
}

void DataStream::remove_first(unsigned max_bytes) {
	ack.release();

	unique_lock lock(mtx);
	if (stream.empty())
		return;

	auto front = stream.front();

	if (front.second.size() <= max_bytes) {
		unsigned size = front.second.size();

		stream.erase(stream.begin());

		if (!stream.empty())
			base = stream.front().first;
		else
			base += size;
	} else {
		front.second.erase(front.second.begin(), front.second.begin() + max_bytes);
		front.first += max_bytes;

		stream.erase(stream.begin());
		stream.push_front(front);

		base = stream.front().first;
	}
}


void DataStream::remove_until(unsigned seq_num) {
	ack.release();

	unique_lock lock(mtx);
	unsigned max_bytes = seq_num - base;

	if (stream.empty() || seq_num <= base)
		return;

	auto front = stream.front();

	if (front.second.size() <= max_bytes) {
		unsigned size = front.second.size();

		stream.erase(stream.begin());
		
		if (!stream.empty())
			base = stream.front().first;
		else
			base += size;
	} else {
		front.second.erase(front.second.begin(), front.second.begin() + max_bytes);
		front.first += max_bytes;

		stream.erase(stream.begin());
		stream.push_front(front);

		base = stream.front().first;
	}
}

pair<unsigned, vector<uint8_t>> DataStream::read_first(unsigned max_bytes) {
	unique_lock lock(mtx);

	if (stream.empty()) 
		return {0, {}};

	pair<unsigned, vector<uint8_t>> &front = stream.front();

	if (front.second.size() < max_bytes)
		max_bytes = front.second.size();

	pair<unsigned, vector<uint8_t>> res = {front.first, vector<uint8_t>{front.second.begin(), front.second.begin() + max_bytes}};
	return res;
}

void DataStream::write(unsigned seq_num, vector<uint8_t> bytes) {
	unique_lock lock(mtx);

	auto it = stream.begin();
	while (it != stream.end() && it->first < seq_num)
		it++;

	if (it != stream.begin()) {
		auto prev = std::prev(it);

		if (seq_num <= prev->first + prev->second.size())
			prev->second.insert(prev->second.end(), bytes.begin() + prev->first + prev->second.size() - seq_num, bytes.end());
		else
			stream.insert(it, pair(seq_num, bytes));
	} else {
		stream.insert(it, pair(seq_num, bytes));
		base = seq_num;
	}

 	if (it != stream.end() && it->first <= seq_num + bytes.size()) {
		auto prev = std::prev(it);

 		prev->second.insert(prev->second.end(), it->second.begin() + seq_num + bytes.size() - it->first, it->second.end());
 	}

	data.release();
}

unsigned DataStream::write(vector<uint8_t> &bytes) {
	unique_lock lock(mtx);
	data.release();

	if (stream.empty()) {
		stream.push_front(pair(base, bytes));
		return base;
	} else {
		auto &back = stream.back();
		back.second.insert(
		    back.second.end(),
		    bytes.begin(),
		    bytes.end()
		);
		return back.first + back.second.size();
	}
}

unsigned DataStream::get_base() {
	shared_lock lock(mtx);

	return base;
}

unsigned DataStream::get_expected_seq_num() {
	shared_lock lock(mtx);

	if (stream.empty())
		return base;
	else
		return stream.front().first + stream.front().second.size();
}
