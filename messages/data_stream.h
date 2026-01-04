#pragma once
#include <unistd.h>
#include <array>
#include <mutex>
#include <vector>
#include <list>
#include <condition_variable>

#define BUFF_SIZE 65536

using namespace std;

class DataStream {
private:
	array<uint8_t, BUFF_SIZE> stream;
	list<pair<unsigned, unsigned>> blocks;
	bool empty;
	mutex mtx;
	condition_variable empty_cv;

public:
    DataStream() = default;
    DataStream(const DataStream&) = delete;
    DataStream& operator=(const DataStream&) = delete;
    DataStream(DataStream&&) = delete;
    DataStream& operator=(DataStream&&) = delete;

	DataStream(unsigned base);
	void wait_for_data();
	void wait_for_empty(unsigned time);
	void remove_first(unsigned max_bytes);
	void remove_until(unsigned seq_num);
	pair<unsigned, vector<uint8_t>> read_first(unsigned max_bytes);
	void write(unsigned seq_num, const vector<uint8_t> &bytes);
	unsigned write(const vector<uint8_t> &bytes);
	unsigned get_base();
	unsigned get_expected_seq_num();
};