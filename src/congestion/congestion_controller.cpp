#include "secure_socket/congestion/congestion_controller.hpp"
#include "secure_socket/congestion/congestion_avoidance.hpp"
#include "secure_socket/congestion/congestion_state.hpp"
#include "secure_socket/congestion/fast_recovery.hpp"
#include "secure_socket/congestion/slow_start.hpp"
#include "secure_socket/logger/logger.hpp"

#define INITIAL_THRESHOLD 65536

using namespace std;

CongestionController::CongestionController()
    : recieve_window(1), rtt_calculator(),
      state(make_unique<SlowStart>(INITIAL_THRESHOLD)) {
#ifdef ENABLE_LOGGING
  Logger::event("CongestionController, " + to_string((size_t)this),
                "Instancia creada con SlowStart (" +
                    to_string((size_t)state.get()) + ") y RTTCalculator (" +
                    to_string((size_t)&rtt_calculator) + ").");
#endif
}

void CongestionController::packet_sent(unsigned seq_num) {
  unique_lock lock(mtx);

  rtt_calculator.packet_sent(seq_num);
}

pair<bool, bool> CongestionController::ack_arrives(unsigned ack_num,
                                                   unsigned removed,
                                                   uint16_t recieve_window) {
  unique_lock lock(mtx);

  this->recieve_window = recieve_window;

  rtt_calculator.ack_arrives(ack_num);

  auto new_state = state->ack_arrives(ack_num, removed);
  bool state_change = new_state != NULL;
  if (state_change) {
#ifdef ENABLE_LOGGING
    string new_state_name = dynamic_cast<CongestionAvoidance *>(new_state.get())
                                ? "CongestionAvoidance"
                            : dynamic_cast<FastRecovery *>(new_state.get())
                                ? "FastRecovery"
                                : "SlowStart";
    Logger::event("CongestionController, " + to_string((size_t)this),
                  "Cambiando de estado a " + new_state_name + " (" +
                      to_string((size_t)new_state.get()) + ").");
#endif
    state = std::move(new_state);
  }

  bool fast_recovery = dynamic_cast<FastRecovery *>(state.get());

  // Si se pasó al estado de Fast Recovery con este ACK, es necesaria una
  // retransmisión rápida
  bool fast_retransmit = fast_recovery && state_change;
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
  if (new_state) {
#ifdef ENABLE_LOGGING
    string new_state_name = dynamic_cast<CongestionAvoidance *>(new_state.get())
                                ? "CongestionAvoidance"
                            : dynamic_cast<FastRecovery *>(new_state.get())
                                ? "FastRecovery"
                                : "SlowStart";
    Logger::event("CongestionController, " + to_string((size_t)this),
                  "Cambiando de estado a " + new_state_name + " (" +
                      to_string((size_t)new_state.get()) + ").");
#endif
    state = std::move(new_state);
  }
}

unsigned CongestionController::get_max_sendable() {
  unique_lock lock(mtx);

  auto congestion_window = state->get_congestion_window();

  if (recieve_window < congestion_window)
    return recieve_window;

  return congestion_window;
}
