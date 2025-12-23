#pragma once
#include <unistd.h>
#include <queue>
#include <shared_mutex>
#include <vector>

using namespace std;

class DataStream {
private:
	vector<uint8_t> stream;
	unsigned base;
	shared_mutex mtx;

public:
	void remove_first(unsigned max_bytes);
	pair<unsigned, vector<uint8_t>> read_first(unsigned max_bytes);
	void write(unsigned seq_num, vector<uint8_t> bytes);
	void write(vector<uint8_t> bytes);
};