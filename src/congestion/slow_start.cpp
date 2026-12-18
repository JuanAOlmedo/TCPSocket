#include "secure_socket/congestion/slow_start.hpp"
#include "secure_socket/congestion/congestion_avoidance.hpp"
#include "secure_socket/congestion/fast_recovery.hpp"
#include "secure_socket/logger/logger.hpp"

#include <cstddef>

SlowStart::SlowStart(unsigned thresh)
    : CongestionState(thresh, MTU, 0, 0), timer_factor(1) {}

unique_ptr<CongestionState> SlowStart::ack_arrives(unsigned ack_num,
                                                   unsigned removed) {
  congestion_window += removed;
#ifdef ENABLE_LOGGING
  Logger::event("SlowStart, " + to_string((size_t)this),
                "Cambiando ventana de congestión a " +
                    to_string(congestion_window));
#endif

  timer_factor = 1;

  if (last_ack_received < ack_num) {
    last_ack_received = ack_num;
    times_received = 1;
  } else if (last_ack_received <= ack_num)
    times_received++;

  if (times_received >= 3) {
#ifdef ENABLE_LOGGING
    Logger::event("SlowStart, " + to_string((size_t)this),
                  "Cambiando ventana de congestión a " +
                      to_string(congestion_window / 2));
#endif

    // Se recibieron tres ACKs iguales, pasar al estado FastRecovery
    return make_unique<FastRecovery>(congestion_window / 2, thresh + 3 * MTU,
                                     last_ack_received);
  } else if (congestion_window >= thresh)
    // Se pasó el umbral de congestión, pasar al estado CongestionAvoidance
    return make_unique<CongestionAvoidance>(thresh, congestion_window,
                                            last_ack_received);

  // No se alcanzó el umbral, seguir en SlowStart
  return nullptr;
}

unique_ptr<CongestionState> SlowStart::timeout() {
  thresh = congestion_window / 2;

  congestion_window = MTU;
#ifdef ENABLE_LOGGING
  Logger::event("SlowStart, " + to_string((size_t)this),
                "Cambiando ventana de congestión a " +
                    to_string(congestion_window));
#endif

  if (timer_factor < 16)
    timer_factor *= 2;

  times_received = 0;
  return nullptr;
}

unsigned SlowStart::get_timer_factor() const { return timer_factor; }
