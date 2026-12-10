#pragma once
#include "./state.hpp"

// Estado inicial del socket, a partir del cuál se va al estado
// Listening o Client
class Initialized : public State {
public:
  explicit Initialized(int skt);
  void bind(const sockaddr_in addr) override;
  unique_ptr<State> listen() override;
  unique_ptr<State> connect(const sockaddr_in addr) override;
};
