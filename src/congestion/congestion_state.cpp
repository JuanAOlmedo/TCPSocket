#include "secure_socket/congestion/congestion_state.hpp"

CongestionState::CongestionState(unsigned thresh, unsigned congestion_window,
                                 unsigned last_ack_recieved,
                                 unsigned times_recieved)
    : thresh(thresh), congestion_window(congestion_window),
      last_ack_recieved(last_ack_recieved), times_recieved(times_recieved) {}

unsigned CongestionState::get_congestion_window() const {
  return congestion_window;
}
