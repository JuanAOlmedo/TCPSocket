#pragma once
#include <chrono>
#include <mutex>

using namespace std;

class RTTCalculator {
private:
	chrono::steady_clock::time_point sent_at;
	unsigned seq_num;
	mutex mtx;
	bool calculating;
	bool initialized;
	unsigned rtt, dev_rtt;
public:
	RTTCalculator();
	void cancel_sample();
	unsigned get_timer_value();
	void ack_arrives(uint32_t ack_num);
	void packet_sent(uint32_t seq_num);
};