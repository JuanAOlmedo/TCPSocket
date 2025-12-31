#include "./state.h"
#include "../sockets.h"
#include "../messages/message.h"
#include <thread>

using namespace std;

Client::Client(int skt, sockaddr_in address)
	: Connected(skt, address) {
	this->in_queue = make_shared<MessageQueue>();

	thread t(&Client::reciever, this);
	t.detach();
}

void Client::start() {
    sender_thread = std::thread(&Client::sender, this);
    processor_thread = std::thread(&Client::processor, this);
    reciever_thread = std::thread(&Client::reciever, this);
}

void Client::reciever() {
	uint8_t buffer[MAX_PKT];
	sockaddr addr{};

	while (running.load()) {
		socklen_t length = sizeof(sockaddr);
		int recvd = recvfrom(skt, buffer, MAX_PKT, 0, &addr, &length);
		
		if (length < sizeof(sockaddr_in) || (addr.sa_family != AF_INET && addr.sa_family != AF_UNSPEC))
			continue; // No es IPv4

		sockaddr_in addr_in = *reinterpret_cast<sockaddr_in *>(&addr);

		if (addr_in.sin_port != address.sin_port || addr_in.sin_addr.s_addr != address.sin_addr.s_addr)
			continue; // No es del correcto

		in_queue->push(Message::from_bytes(buffer, recvd));
	}
}

void Client::close() {
	running.store(false);
    shutdown(skt, SHUT_RDWR);

    if (sender_thread.joinable())
        sender_thread.join();

    if (processor_thread.joinable())
        processor_thread.join();

    if (reciever_thread.joinable())
        reciever_thread.join();

    ::close(skt);
}