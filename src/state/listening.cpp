#include "secure_socket/state/listening.hpp"
#include "secure_socket/message/message.hpp"
#include "secure_socket/secure_socket.hpp"
#include "secure_socket/state/server.hpp"

using namespace std;

Listening::Listening(int skt) { this->skt = skt; }

void Listening::start() {
  receiver_thread = std::thread(&Listening::receiver, this);
}

void Listening::receiver() {
  uint8_t buffer[MAX_PKT];
  sockaddr addr{};

  while (running.load()) {
    socklen_t length = sizeof(sockaddr);

    ssize_t recvd = recvfrom(skt, buffer, MAX_PKT, 0, &addr, &length);

    if (recvd < 0) {
      perror("recvfrom");
      continue;
    }

    sockaddr_in addr_in = *reinterpret_cast<sockaddr_in *>(&addr);
    Message m = Message::from_bytes(buffer, recvd);

    pair<uint32_t, unsigned short> key(addr_in.sin_addr.s_addr,
                                       addr_in.sin_port);

    // connections se usa para implementar multiplexación de paquetes entre
    // todos los servidores conectados según IP y puerto origen.
    connections_mtx.lock();
    auto value = connections.find(key);

    if (value != connections.end()) {
      // Ya existe una conexión con el cliente que mandó el paquete.
      // Asignarle a él el paquete.
      value->second->push(std::move(m));
    } else if (m.is_syn() && recvd == sizeof(header)) {
      // El paquete que llegó es de un nuevo cliente, añadirlo a la cola de
      // requests.
      tuple<uint32_t, unsigned short, unsigned> t(
          addr_in.sin_addr.s_addr, addr_in.sin_port, m.get_sequence_num());

      requests_mtx.lock();
      requests.push(t);
      requests_mtx.unlock();
      requests_semaphore
          .release(); // Despertar a Listening::accept() cuando sea ejecutada.
    }

    connections_mtx.unlock();
  }
}

unique_ptr<SecureSocket> Listening::accept() {
  // Esperar a que llegue algún SYN
  requests_semaphore.acquire();

  requests_mtx.lock();
  auto request = requests.front();
  requests.pop();
  requests_mtx.unlock();

  // Enviar SYN ACK
  sockaddr_in addr{};
  addr.sin_family = AF_INET;
  addr.sin_addr.s_addr = get<0>(request);
  addr.sin_port = get<1>(request);

  Message m = Message::create_synack(get<2>(request) + 1);
  auto bytes = std::move(m).to_bytes();
  if (sendto(skt, bytes.data(), bytes.size(), 0,
             reinterpret_cast<const sockaddr *>(&addr),
             sizeof(sockaddr_in)) < 0)
    perror("send");

  shared_ptr<MessageQueue> msgq = make_shared<MessageQueue>();
  unique_ptr<Server> server = make_unique<Server>(skt, this, addr, msgq);
  server->start();

  connections_mtx.lock();
  connections.insert(pair(pair(get<0>(request), get<1>(request)), msgq));
  connections_mtx.unlock();

  return make_unique<SecureSocket>(std::move(server));
}

void Listening::disconnect(sockaddr_in addr) {
  unique_lock lock(connections_mtx);

  auto connection = connections.find(pair(addr.sin_addr.s_addr, addr.sin_port));
  connections.erase(connection);
}

void Listening::close() {
  running.store(false);
  ::close(skt);

  if (receiver_thread.joinable())
    receiver_thread.join();
}
