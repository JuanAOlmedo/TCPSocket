#include "./state/state.h"
#include "./sockets.h"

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

void SecureSocket::connect(const sockaddr_in addr) {
	state = state->connect(addr);
}

void SecureSocket::listen() {
	state = state->listen();
}

unique_ptr<SecureSocket> SecureSocket::accept() {
	return state->accept();
}

int SecureSocket::send(const void *buffer, size_t size) {
	return state->send(buffer, size);
}

vector<uint8_t> SecureSocket::recieve() {
	return state->recieve();
}
