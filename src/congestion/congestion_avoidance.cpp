#include "secure_socket/congestion/congestion_avoidance.hpp"
#include "secure_socket/congestion/fast_recovery.hpp"
#include "secure_socket/congestion/slow_start.hpp"
#include "secure_socket/logger/logger.hpp"

using namespace std;

CongestionAvoidance::CongestionAvoidance(unsigned thresh,
                                         unsigned congestion_window,
                                         unsigned last_ack_recieved)
    : CongestionState(thresh, congestion_window, last_ack_recieved, 0) {}

unique_ptr<CongestionState> CongestionAvoidance::ack_arrives(unsigned ack_num,
                                                             unsigned removed) {
  if (last_ack_recieved < ack_num) {
    congestion_window = removed * (MTU / congestion_window);
#ifdef ENABLE_LOGGING
    Logger::event("CongestionAvoidance, " + to_string((size_t)this),
                  "Cambiando ventana de congestión a " +
                      to_string(congestion_window));
#endif

    last_ack_recieved = ack_num;
    return nullptr;
  } else if (last_ack_recieved <= ack_num) {
    times_recieved++;
  }

  if (times_recieved >= 3)
    // Se recibieron tres ACKs iguales, pasar al estado FastRecovery
    return make_unique<FastRecovery>(congestion_window / 2, thresh + 3 * MTU,
                                     last_ack_recieved);

  return nullptr;
}

unique_ptr<CongestionState> CongestionAvoidance::timeout() {
  #ifdef ENABLE_LOGGING
      Logger::event("CongestionAvoidance, " + to_string((size_t)this),
                    "Cambiando ventana de congestión a " +
                        to_string(congestion_window / 2));
  #endif
  return make_unique<SlowStart>(congestion_window / 2);
}

unsigned CongestionAvoidance::get_timer_factor() const { return 1; }
