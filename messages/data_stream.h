#pragma once
#include <unistd.h>
#include <queue>
#include <shared_mutex>
#include <vector>
#include <list>
#include <semaphore>

using namespace std;

class DataStream {
private:
	list<pair<unsigned, vector<uint8_t>>> stream;
	unsigned base;
	shared_mutex mtx;
	binary_semaphore data{0};
	binary_semaphore ack{0};

public:
    DataStream() = default;
    DataStream(const DataStream&) = delete;
    DataStream& operator=(const DataStream&) = delete;
    DataStream(DataStream&&) = delete;
    DataStream& operator=(DataStream&&) = delete;

	DataStream(unsigned base);
	void wait_for_data();
	void wait_for_removal(unsigned time);
	void remove_first(unsigned max_bytes);
	void remove_until(unsigned seq_num);
	pair<unsigned, vector<uint8_t>> read_first(unsigned max_bytes);
	void write(unsigned seq_num, vector<uint8_t> bytes);
	unsigned write(vector<uint8_t> &bytes);
	unsigned get_base();
	unsigned get_expected_seq_num();
};