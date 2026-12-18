#pragma once
#include <cstring>
#include <memory>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#include <vector>

using namespace std;

class State;

class SecureSocket {
private:
  unique_ptr<State> state;

public:
  explicit SecureSocket(unique_ptr<State> state);
  ~SecureSocket();

  bool is_valid();
  // Crea un socket
  SecureSocket();
  // Le asigna al socket la dirección especificada
  // PRE: No se está conectado ni escuchando
  void bind(const sockaddr_in addr);
  void bind(const string &ip, uint16_t port);
  // Establece una conexión con la dirección especificada
  void connect(const sockaddr_in addr);
  void connect(const string &ip, uint16_t port);
  // Espera a recibir una conexión
  // PRE: No se está conectado ni escuchando
  void listen();
  // Se acepta una conexión que haya sido pedida. Devuelve un socket ya
  // conectado PRE: Se está escuchando
  unique_ptr<SecureSocket> accept();
  // Se envía el buffer entero a través de la conexión
  // de forma confiable
  void send(const void *buffer, size_t size);
  // Lee bytes que hayan llegado
  vector<uint8_t> receive();
};
