#include "secure_socket/congestion/congestion_avoidance.h"
#include <iostream>

using namespace std;

void CongestionAvoidance::ack_arrives(unsigned ack_num, unsigned removed) {
    // Implementación básica: aumentar cwnd linealmente
    cout << "[CongestionAvoidance] ACK recibido: " << ack_num << ". Aumentando cwnd linealmente." << endl;
    // Aquí iría la lógica real para incrementar cwnd
}

void CongestionAvoidance::timeout() {
    // Implementación básica: reducir cwnd en caso de timeout
    cout << "[CongestionAvoidance] Timeout detectado. Reducción de cwnd." << endl;
    // Aquí iría la lógica real para reducir cwnd
}

bool CongestionAvoidance::fast_retransmission_necessary() {
    // Implementación básica: retornar falso por defecto
    cout << "[CongestionAvoidance] Consulta de retransmisión rápida." << endl;
    return false;
}
