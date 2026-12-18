#pragma once
#include "./connected.hpp"

// Estado del socket en el que ya se está conectado a un Server
class Client : public Connected {
private:
  thread receiver_thread;
  void receiver();

public:
  void start();
  void close() override;
  Client(int skt, sockaddr_in address);
};
