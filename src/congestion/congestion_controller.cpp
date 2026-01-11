#include "secure_socket/congestion/congestion_controller.h"
#include "secure_socket/stream/data_stream.h"
#include <cmath>
#include <algorithm>
#include <iostream>

using namespace std;

CongestionController::CongestionController()
	: rtt_calculator() {
	last_ack_recieved = 0;
	times_recieved = 0;
	congestion_window = MTU;
	recieve_window = MTU;
	timer_factor = 1;
}

void CongestionController::packet_sent(unsigned seq_num) {
	unique_lock lock(mtx);

	rtt_calculator.packet_sent(seq_num);
}

void CongestionController::ack_arrives(unsigned ack_num, unsigned removed, uint16_t recieve_window) {
	unique_lock lock(mtx);

	rtt_calculator.ack_arrives(ack_num);

	congestion_window += removed;
	timer_factor = 1;

	this->recieve_window = recieve_window;

	if (last_ack_recieved < ack_num) {
		last_ack_recieved = ack_num;
		times_recieved = 1;
	} else if (last_ack_recieved == ack_num) {
		times_recieved++;
	}
}

unsigned CongestionController::get_timer_value() {
	unique_lock lock(mtx);

	return rtt_calculator.get_timer_value() * timer_factor;
}

unsigned CongestionController::get_rtt() {
	unique_lock lock(mtx);

	return rtt_calculator.get_rtt();
}

void CongestionController::timeout() {
	unique_lock lock(mtx);

	if (congestion_window >= 2 * MTU)
		congestion_window /= 2;
	else
		congestion_window = MTU;

	if (timer_factor < 16)
		timer_factor *= 2;

	rtt_calculator.cancel_sample();
}

bool CongestionController::fast_retransmission_necessary() {
	unique_lock lock(mtx);

	if (times_recieved > 3) {
		times_recieved = 0;
		return true;
	}

	return false;
}

unsigned CongestionController::get_max_sendable() {
	unique_lock lock(mtx);

	if (recieve_window < congestion_window)
		return recieve_window;

	return congestion_window;
}
