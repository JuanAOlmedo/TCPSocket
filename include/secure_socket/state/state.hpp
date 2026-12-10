#pragma once
#include <cstring>
#include <memory>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#include <vector>

#define MAX_PKT 65536

class SecureSocket;

using namespace std;

// Modela el estado de los sockets usando el patrón de diseño State.
// El estado puede ser Initialized, Connected o Listening. Si es Connected,
// puede ser a su vez Client o Server
class State {
protected:
  int skt;
  sockaddr_in address;

public:
  virtual ~State() = default;
  virtual void close();
  virtual void bind(const sockaddr_in addr);
  virtual void send(const void *buffer, size_t size);
  virtual vector<uint8_t> recieve();
  virtual unique_ptr<State> listen();
  virtual unique_ptr<SecureSocket> accept();
  virtual unique_ptr<State> connect(const sockaddr_in addr);
};
