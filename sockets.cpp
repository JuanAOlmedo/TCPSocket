#include "./state/state.h"
#include "./sockets.h"
#include <thread>
#include <chrono>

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

void SecureSocket::send(const void *buffer, size_t size) {
	state->send(buffer, size);
}

void SecureSocket::recieve() {
	state->recieve();
}

void atender(unique_ptr<SecureSocket> client) {
	client->recieve();
	const char* msg = "hola udp";

	client->send(msg, std::strlen(msg));
	this_thread::sleep_for(std::chrono::seconds(1));
}

void llamar() {
	SecureSocket skt;
	sockaddr_in addr{};
	addr.sin_family = AF_INET;
	addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	addr.sin_port = htons(8085);

	skt.bind(addr);
	addr.sin_port = htons(8090);
	skt.connect(addr);
	const char* msg = "hooola";

	cout << "Enviando" << endl;
	skt.send(msg, std::strlen(msg));
	this_thread::sleep_for(std::chrono::seconds(1));
	cout << "Reciviendo" << endl;
	skt.recieve();
	this_thread::sleep_for(std::chrono::seconds(10));

	SecureSocket skt2;
	addr.sin_family = AF_INET;
	addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	addr.sin_port = htons(8086);

	skt2.bind(addr);
	addr.sin_port = htons(8090);
	skt2.connect(addr);
	msg = "hooosla";

	cout << "Enviando" << endl;
	skt2.send(msg, std::strlen(msg));
	this_thread::sleep_for(std::chrono::seconds(1));
	cout << "Reciviendo" << endl;
	skt2.recieve();
}

int main() {
	SecureSocket skt;
	sockaddr_in addr{};
	addr.sin_family = AF_INET;
	addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	addr.sin_port = htons(8090);

	skt.bind(addr);
	skt.listen();
	thread t2(llamar);
	while (true) {
		unique_ptr<SecureSocket>client = skt.accept();
		thread t(atender, move(client));
		t.detach();
	}

	return 0;	
}
