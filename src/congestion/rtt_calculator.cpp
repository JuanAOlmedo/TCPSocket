#include "secure_socket/congestion/rtt_calculator.hpp"
#include "secure_socket/logger/logger.hpp"

#include <algorithm>
#include <cmath>

#define MIN_RTT 10

using namespace std;

RTTCalculator::RTTCalculator() {
  rtt = 0;
  dev_rtt = 0;
  seq_num = 0;
  calculating = false;
  initialized = false;
}

void RTTCalculator::packet_sent(unsigned seq_num) {
  if (!calculating) {
    calculating = true;
    sent_at = chrono::steady_clock::now();
    this->seq_num = seq_num;
  }
}

void RTTCalculator::ack_arrives(unsigned ack_num) {
  if (calculating && seq_num < ack_num) {
    calculating = false;

    auto now = chrono::steady_clock::now();
    auto sample_rtt =
        chrono::duration_cast<std::chrono::milliseconds>(now - sent_at).count();

    sample_rtt = std::max(sample_rtt, (long long)MIN_RTT);

    if (initialized) {
      dev_rtt = 0.875 * rtt + 0.125 * std::abs(static_cast<float>(sample_rtt) -
                                               static_cast<float>(rtt));
      rtt = 0.75 * rtt + 0.25 * static_cast<float>(sample_rtt);
    } else {
      initialized = true;
      dev_rtt = sample_rtt / 2;
      rtt = sample_rtt;
    }

#ifdef ENABLE_LOGGING
    Logger::event("RTTCalculator, " + to_string((size_t)this),
                  "Cambiando estimación de RTT a " + to_string(rtt) +
                      " con dev " + to_string(dev_rtt) + ".");
#endif
  }
}

unsigned RTTCalculator::get_timer_value() {
  if (initialized)
    return rtt + 4 * dev_rtt;

  return 1000;
}

unsigned RTTCalculator::get_rtt() {
  if (initialized)
    return rtt;

  return 500;
}

void RTTCalculator::cancel_sample() { calculating = false; }
