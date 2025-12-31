#pragma once
#include <cstring>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <iostream>
#include <memory>
#include <map>
#include <queue>

using namespace std;

class State;

class SecureSocket {
private:
	unique_ptr<State> state;

public:
	SecureSocket();
	SecureSocket(unique_ptr<State> state);
	~SecureSocket();

	bool is_valid();
	void bind(const sockaddr_in addr);
	void connect(const sockaddr_in addr);
	void listen();
	unique_ptr<SecureSocket> accept();
	void send(const void *buffer, size_t size);
	vector<uint8_t> recieve();
};
