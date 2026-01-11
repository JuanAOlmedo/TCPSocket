#include "secure_socket/state/state.h"
#include "secure_socket/secure_socket.h"
#include "secure_socket/message/message.h"
#include <thread>

using namespace std;

void State::close() {
	::close(skt);
}

void State::bind(const sockaddr_in addr) {
	throw runtime_error("Ya está conectado o escuchando");
}

void State::send(const void *buffer, size_t size) {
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

unique_ptr<State> State::connect(const sockaddr_in addr) {
	throw runtime_error("Ya está conectado o escuchando");
}