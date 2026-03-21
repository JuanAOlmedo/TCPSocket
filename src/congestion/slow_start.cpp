#include "include/secure_socket/congestion/slow_start.h"

SlowStart::SlowStart(unsigned thresh) :
    congestion_window(MTU), last_ack_recieved(0), times_recieved(0), timer_factor(1), thresh(thresh) {}

void SlowStart::ack_arrives(unsigned ack_num, unsigned removed) {
    congestion_window += removed;

    timer_factor = 1;

	if (last_ack_recieved < ack_num) {
		last_ack_recieved = ack_num;
		times_recieved = 1;
	} else if (last_ack_recieved == ack_num) {
		times_recieved++;
	}
}

void SlowStart::timeout() {
    // Implementación inicial: lógica de slow start al ocurrir timeout
    // Ejemplo: reiniciar la ventana de congestión a 1 MSS
}

bool SlowStart::fast_retransmission_necessary() {
    // Implementación inicial: determinar si es necesaria retransmisión rápida
    return false;
}
