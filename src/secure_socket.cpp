#include <arpa/inet.h>
#include "secure_socket/state/state.h"
#include "secure_socket/state/initialized.h"
#include "secure_socket/secure_socket.h"

using namespace std;

SecureSocket::SecureSocket() {
	int skt = socket(AF_INET, SOCK_DGRAM, 0);
	state = make_unique<Initialized>(skt);
}

SecureSocket::SecureSocket(unique_ptr<State> state) {
	this->state = move(state);
}

SecureSocket::~SecureSocket() {
	state->close();
}

bool SecureSocket::is_valid() {
	return false; // TODO
}

void SecureSocket::bind(const sockaddr_in addr) {
	state->bind(addr);
}

void SecureSocket::bind(string ip, uint16_t port) {
	sockaddr_in addr;
	addr.sin_family = AF_INET;
	addr.sin_port = htons(port);
	addr.sin_addr.s_addr = inet_addr(ip.c_str());
	state->bind(addr);
}

void SecureSocket::connect(const sockaddr_in addr) {
	state = state->connect(addr);
}

void SecureSocket::connect(string ip, uint16_t port) {
	sockaddr_in addr;
	addr.sin_family = AF_INET;
	addr.sin_port = htons(port);
	addr.sin_addr.s_addr = inet_addr(ip.c_str());
	state = state->connect(addr);
}

void SecureSocket::listen() {
	state = state->listen();
}

unique_ptr<SecureSocket> SecureSocket::accept() {
	return state->accept();
}

void SecureSocket::send(const void *buffer, size_t size) {
	state->send(buffer, size);
}

vector<uint8_t> SecureSocket::recieve() {
	return state->recieve();
}
