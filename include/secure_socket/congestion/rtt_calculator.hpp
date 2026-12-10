#pragma once
#include <chrono>

using namespace std;

// Calcula el RTT a partir de llegadas de ACKs y envíos de mensajes.
// Además, maneja el tiempo de timer que se debería usar para timeouts.
class RTTCalculator {
private:
  chrono::steady_clock::time_point sent_at;
  unsigned seq_num;
  bool calculating;
  bool initialized;
  unsigned rtt, dev_rtt;

public:
  RTTCalculator();

  void ack_arrives(uint32_t ack_num);
  void packet_sent(uint32_t seq_num);
  unsigned get_rtt();
  // Devuelve el valor de temporizador recomendado
  unsigned get_timer_value();
  // Cancelar muestra si, por ejemplo, hubo un timeout y va a haber
  // posiblemente un paquete duplicado en la red.
  void cancel_sample();
};
