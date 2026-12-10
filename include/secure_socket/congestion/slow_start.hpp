#pragma once
#include "congestion_state.hpp"

using namespace std;

class SlowStart : public CongestionState {
private:
  unsigned timer_factor;

public:
  explicit SlowStart(unsigned thresh);
  unique_ptr<CongestionState> ack_arrives(unsigned ack_num,
                                          unsigned removed) override;
  unique_ptr<CongestionState> timeout() override;
  unsigned get_timer_factor() const override;
};
