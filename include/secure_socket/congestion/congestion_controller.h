#pragma once
#include <chrono>
#include <mutex>
#include "./rtt_calculator.h"
#include "./congestion_state.h"
#include <memory>

using namespace std;

class CongestionController {
private:
	uint16_t recieve_window;
	RTTCalculator rtt_calculator;
	mutex mtx;
	unique_ptr<CongestionState> state;

public:
	CongestionController();
	pair<bool, bool> ack_arrives(uint32_t ack_num, unsigned removed, uint16_t recieve_window);
	void packet_sent(uint32_t seq_num);
	void timeout();
	unsigned get_max_sendable();
	unsigned get_timer_value();
	unsigned get_rtt();
};
