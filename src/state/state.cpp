#include "secure_socket/state/state.hpp"
#include "secure_socket/secure_socket.hpp"

using namespace std;

void State::close() { ::close(skt); }

void State::bind([[maybe_unused]] const sockaddr_in addr) {
  throw runtime_error("Ya está conectado o escuchando");
}

void State::send([[maybe_unused]] const void *buffer,
                 [[maybe_unused]] size_t size) {
  throw runtime_error("Conectar o escuchar antes");
}

vector<uint8_t> State::recieve() {
  throw runtime_error("Conectar o escuchar antes");
}

unique_ptr<State> State::listen() {
  throw runtime_error("Ya está conectado o escuchando");
}

unique_ptr<SecureSocket> State::accept() {
  throw runtime_error("Ya está conectado o escuchando");
}

unique_ptr<State> State::connect([[maybe_unused]] const sockaddr_in addr) {
  throw runtime_error("Ya está conectado o escuchando");
}
