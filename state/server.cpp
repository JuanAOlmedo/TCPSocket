#include "./state.h"
#include "../sockets.h"
#include "../messages/message.h"
#include "../messages/message_queue.h"
#include <thread>

using namespace std;

Server::Server(int skt, Listening *parent, sockaddr_in address, shared_ptr<MessageQueue> msgq) {
	this->skt = skt;
	this->parent = parent;
	this->address = address;
	this->msgq = msgq;
}

void Server::recieve() {
	auto m = msgq->read_message();
	
	for (auto i: m)
		cout << i;
	cout << endl;
}

void Server::close() {
	parent->disconnect(address);
}