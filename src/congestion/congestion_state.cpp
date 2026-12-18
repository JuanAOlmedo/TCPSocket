#include "secure_socket/congestion/congestion_state.hpp"

CongestionState::CongestionState(unsigned thresh, unsigned congestion_window,
                                 unsigned last_ack_received,
                                 unsigned times_received)
    : thresh(thresh), congestion_window(congestion_window),
      last_ack_received(last_ack_received), times_received(times_received) {}

unsigned CongestionState::get_congestion_window() const {
  return congestion_window;
}
