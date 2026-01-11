#pragma once
#include "./connected.h"

class Listening;

class Server: public Connected {
private:
	Listening *parent;
public:
	void start();
	void close() override;
	Server(int skt, Listening *parent, sockaddr_in address, shared_ptr<MessageQueue> in_queue);
};