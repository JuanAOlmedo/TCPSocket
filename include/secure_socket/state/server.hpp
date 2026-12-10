#pragma once
#include "./connected.hpp"

class Listening;

// Estado del socket en el que ya se está conectado a un Client
class Server : public Connected {
private:
  // Se guarda una referencia al socket Listening padre
  Listening *parent;

public:
  void start();
  void close() override;
  Server(int skt, Listening *parent, sockaddr_in address,
         shared_ptr<MessageQueue> in_queue);
};
