#include "secure_socket/congestion/congestion_controller.h"
#include "secure_socket/congestion/congestion_state.h"
#include "secure_socket/congestion/slow_start.h"
#include "secure_socket/congestion/congestion_avoidance.h"
#include "secure_socket/congestion/fast_recovery.h"
#include "secure_socket/stream/data_stream.h"
#include <cmath>
#include <algorithm>
#include <iostream>
#include <new>

#define INITIAL_THRESHOLD 65536

using namespace std;

CongestionController::CongestionController()
	: rtt_calculator(), state(make_unique<SlowStart>(INITIAL_THRESHOLD)) {}

void CongestionController::packet_sent(unsigned seq_num) {
	unique_lock lock(mtx);

	rtt_calculator.packet_sent(seq_num);
}

pair<bool, bool> CongestionController::ack_arrives(unsigned ack_num, unsigned removed, uint16_t recieve_window) {
	unique_lock lock(mtx);

	this->recieve_window = recieve_window;

	rtt_calculator.ack_arrives(ack_num);

	auto new_state = state->ack_arrives(ack_num, removed);
	if (new_state)
		state = move(new_state);

	bool fast_recovery = dynamic_cast<FastRecovery*>(state.get());

    // Si se pasó al estado de Fast Recovery con este ACK, es necesaria una retransmisión rápida
	bool fast_retransmit = fast_recovery && new_state;
	// Hay nuevos datos para mandar si estamos en Fast Recovery o si el ACK
	// generó que se borraran datos del stream
	bool can_send = fast_recovery || removed > 0;
	return {can_send, fast_retransmit};
}

unsigned CongestionController::get_timer_value() {
	unique_lock lock(mtx);

	return rtt_calculator.get_timer_value() * state->get_timer_factor();
}

unsigned CongestionController::get_rtt() {
	unique_lock lock(mtx);

	return rtt_calculator.get_rtt();
}

void CongestionController::timeout() {
	unique_lock lock(mtx);

	rtt_calculator.cancel_sample();

	auto new_state = state->timeout();
	if (new_state)
		state = move(new_state);
}

unsigned CongestionController::get_max_sendable() {
	unique_lock lock(mtx);

	auto congestion_window = state->get_congestion_window();

	if (recieve_window < congestion_window)
		return recieve_window;

	return congestion_window;
}
