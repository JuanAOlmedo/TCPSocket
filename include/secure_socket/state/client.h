#pragma once
#include "./connected.h"

class Client: public Connected {
private:
	thread reciever_thread;
	void reciever();
public:
	void start();
	void close() override;
	Client(int skt, sockaddr_in address);
};