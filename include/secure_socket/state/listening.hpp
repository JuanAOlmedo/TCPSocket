#pragma once
#include "secure_socket/message/message_queue.hpp"
#include "secure_socket/state/state.hpp"
#include <map>
#include <queue>
#include <semaphore>
#include <thread>

// Estado del socket en el que se esta esperando una conexión por parte
// de un socket Client
class Listening : public State {
private:
  thread receiver_thread;
  map<pair<uint32_t, unsigned short>, shared_ptr<MessageQueue>> connections;
  queue<tuple<uint32_t, unsigned short, unsigned>> requests;
  mutex requests_mtx;
  mutex connections_mtx;
  counting_semaphore<> requests_semaphore{0};
  atomic<bool> running{true};
  void receiver();

public:
  void start();
  explicit Listening(int skt);
  unique_ptr<SecureSocket> accept() override;
  void disconnect(sockaddr_in addr);
  void close() override;
};
