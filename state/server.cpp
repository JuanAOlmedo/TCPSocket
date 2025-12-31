#include "./state.h"
#include "../sockets.h"
#include "../messages/message.h"
#include <thread>

using namespace std;

Server::Server(int skt, Listening *parent, sockaddr_in address, shared_ptr<MessageQueue> in_queue)
	: Connected(skt, address, in_queue) {
	this->parent = parent;
	thread t(&Server::sender, this);
	t.detach();
}

void Server::start() {
    sender_thread = std::thread(&Server::sender, this);
    processor_thread = std::thread(&Server::processor, this);
}

void Server::close() {
	running.store(false);

    if (sender_thread.joinable())
        sender_thread.join();

    if (processor_thread.joinable())
        processor_thread.join();

	parent->disconnect(address);
}