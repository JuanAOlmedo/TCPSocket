#pragma once
#include "./state.h"

class Initialized: public State {
public:
	Initialized(int skt);
	void bind(const sockaddr_in addr) override;
	unique_ptr<State> listen() override;
	unique_ptr<State> connect(const sockaddr_in addr) override;
};