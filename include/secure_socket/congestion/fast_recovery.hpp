#pragma once
#include "congestion_state.hpp"

using namespace std;

class FastRecovery : public CongestionState {
public:
  FastRecovery(unsigned thresh, unsigned congestion_window,
               unsigned last_ack_received);
  unique_ptr<CongestionState>
  ack_arrives(unsigned ack_num, [[maybe_unused]] unsigned removed) override;
  unique_ptr<CongestionState> timeout() override;
  unsigned get_timer_factor() const override;
};
