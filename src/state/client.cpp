#include "secure_socket/state/client.hpp"
#include "secure_socket/message/message.hpp"
#include <thread>

using namespace std;

Client::Client(int skt, sockaddr_in address) : Connected(skt, address) {
  this->in_queue = make_shared<MessageQueue>();
}

void Client::start() {
  sender_thread = std::thread(&Client::sender, this);
  processor_thread = std::thread(&Client::processor, this);
  reciever_thread = std::thread(&Client::reciever, this);

  // Cuando se crea el cliente, enviar un ACK
  Message ack(NULL, 0);

  unsigned base = send_stream.get_base(),
           expected_seq_num = stream.get_expected_seq_num();

  ack.set_ack_num(expected_seq_num);
  ack.set_sequence_num(base);
  ack.set_recieve_window(BUFF_SIZE - (expected_seq_num - base));
  ack.set_urgent();

  out_queue.push(std::move(ack));
}

void Client::reciever() {
  uint8_t buffer[MAX_PKT];
  sockaddr addr{};

  while (running.load()) {
    socklen_t length = sizeof(sockaddr);
    int recvd = recvfrom(skt, buffer, MAX_PKT, 0, &addr, &length);

    if (recvd < 1)
      continue; // Error

    if (length < sizeof(sockaddr_in) ||
        (addr.sa_family != AF_INET && addr.sa_family != AF_UNSPEC))
      continue; // No es IPv4

    sockaddr_in addr_in = *reinterpret_cast<sockaddr_in *>(&addr);

    if (addr_in.sin_port != address.sin_port ||
        addr_in.sin_addr.s_addr != address.sin_addr.s_addr)
      continue; // No es del correcto

    in_queue->push(Message::from_bytes(buffer, static_cast<unsigned int>(recvd)));
  }
}

void Client::close() {
  running.store(false);
  ::close(skt);

  if (sender_thread.joinable())
    sender_thread.join();

  if (processor_thread.joinable())
    processor_thread.join();

  if (reciever_thread.joinable())
    reciever_thread.join();
}
