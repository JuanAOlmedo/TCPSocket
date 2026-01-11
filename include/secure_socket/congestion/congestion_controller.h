#pragma once
#include <chrono>
#include <mutex>
#include "./rtt_calculator.h"

#define MTU 1460

using namespace std;

class CongestionController {
private:
	unsigned last_ack_recieved, times_recieved;
	unsigned congestion_window;
	uint16_t recieve_window;
	unsigned timer_factor;
	RTTCalculator rtt_calculator;
	mutex mtx;

public:
	CongestionController();
	void ack_arrives(uint32_t ack_num, unsigned removed, uint16_t recieve_window);
	void packet_sent(uint32_t seq_num);
	void timeout();
	unsigned get_max_sendable();
	unsigned get_timer_value();
	unsigned get_rtt();
	bool fast_retransmission_necessary();
};