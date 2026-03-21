#include "secure_socket/congestion/fast_recovery.h"

void FastRecovery::ack_arrives(unsigned ack_num, unsigned removed) {
    // Implementación inicial: lógica de recuperación rápida al recibir ACK
    // Aquí se debería actualizar el estado de la ventana de congestión según el algoritmo Fast Recovery
}

void FastRecovery::timeout() {
    // Implementación inicial: lógica de timeout en Fast Recovery
    // Aquí se debería reducir la ventana de congestión y posiblemente cambiar de estado
}

bool FastRecovery::fast_retransmission_necessary() {
    // Implementación inicial: determinar si es necesaria una retransmisión rápida
    // Retornar false por defecto
    return false;
}
