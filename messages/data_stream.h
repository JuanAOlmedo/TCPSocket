#pragma once
#include <unistd.h>
#include <queue>
#include <mutex>
#include <vector>
#include <list>
#include <condition_variable>

using namespace std;

class DataStream {
private:
	list<pair<unsigned, vector<uint8_t>>> stream;
	unsigned base;
	mutex mtx;
	bool empty;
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
	void write(unsigned seq_num, vector<uint8_t> bytes);
	unsigned write(vector<uint8_t> &bytes);
	unsigned get_base();
	unsigned get_expected_seq_num();
};