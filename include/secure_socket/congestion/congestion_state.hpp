#pragma once
#include <memory>

using namespace std;

#define MTU 1460

// Representa el estado de congestión usando un patrón State.
// Los estados se basan en la especificación de TCP Reno y pueden ser
// SlowStart (el inicial), FastRecovery o CongestionAvoidance.
class CongestionState {
protected:
  unsigned thresh, congestion_window, last_ack_recieved, times_recieved;

public:
  virtual ~CongestionState() = default;
  CongestionState(unsigned thresh, unsigned congestion_window,
                  unsigned last_ack_recieved, unsigned times_recieved);
  virtual unique_ptr<CongestionState> ack_arrives(unsigned ack_num,
                                                  unsigned removed) = 0;
  virtual unique_ptr<CongestionState> timeout() = 0;
  unsigned get_congestion_window() const;
  virtual unsigned get_timer_factor() const = 0;
};
