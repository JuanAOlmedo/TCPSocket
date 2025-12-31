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

vector<uint8_t> SecureSocket::recieve() {
	return state->recieve();
}

void atender(unique_ptr<SecureSocket> client) {
	while (true) {
		auto v = client->recieve();
		v.push_back('!');

		client->send(v.data(), v.size());
	}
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
	string s;

	while (true) {
		cout << "> ";
		getline(cin, s);
		skt.send(s.data(), s.size());
		auto v = skt.recieve();
		for (auto i : v)
			cout << i;
		cout << endl;
	}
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
