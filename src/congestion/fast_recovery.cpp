#include "secure_socket/congestion/fast_recovery.hpp"
#include "secure_socket/congestion/congestion_avoidance.hpp"
#include "secure_socket/congestion/slow_start.hpp"
#include "secure_socket/logger/logger.hpp"

FastRecovery::FastRecovery(unsigned thresh, unsigned congestion_window,
                           unsigned last_ack_recieved)
    : CongestionState(thresh, congestion_window, last_ack_recieved, 0) {}

unique_ptr<CongestionState>
FastRecovery::ack_arrives(unsigned ack_num, [[maybe_unused]] unsigned removed) {
  if (ack_num == last_ack_recieved) {
    congestion_window += MTU;
#ifdef ENABLE_LOGGING
    Logger::event("FastRecovery, " + to_string((size_t)this),
                  "Cambiando ventana de congestión a " +
                      to_string(congestion_window));
#endif
    return nullptr;
  } else if (ack_num > last_ack_recieved) {
    return make_unique<CongestionAvoidance>(thresh, thresh, last_ack_recieved);
  }

  return nullptr;
}

unique_ptr<CongestionState> FastRecovery::timeout() {
#ifdef ENABLE_LOGGING
  Logger::event("FastRecovery, " + to_string((size_t)this),
                "Cambiando ventana de congestión a " +
                    to_string(congestion_window / 2));
#endif
  return make_unique<SlowStart>(congestion_window / 2);
}

unsigned FastRecovery::get_timer_factor() const { return 1; }
