#include "secure_socket/state/server.h"
#include "secure_socket/state/listening.h"
#include "secure_socket/secure_socket.h"
#include "secure_socket/message/message.h"
#include <thread>

using namespace std;

Listening::Listening(int skt) {
	this->skt = skt;
}

void Listening::start() {
    reciever_thread = std::thread(&Listening::reciever, this);
}

void Listening::reciever() {
	uint8_t buffer[MAX_PKT];
	sockaddr addr{};

	while (running.load()) {
		socklen_t length = sizeof(sockaddr);

		ssize_t recvd = recvfrom(skt, buffer, MAX_PKT, 0, &addr, &length);
		
		if (recvd < 0) {
		    perror("recvfrom");
		    continue;
		}

		sockaddr_in addr_in = *reinterpret_cast<sockaddr_in *>(&addr);
		Message m = Message::from_bytes(buffer, recvd);

		pair<uint32_t, unsigned short> key(addr_in.sin_addr.s_addr, addr_in.sin_port);
		
		connections_mtx.lock();
		auto value = connections.find(key);

		if (value != connections.end()) {
			value->second->push(move(m));
		} else if (m.is_syn() && recvd == sizeof(header)) {
			tuple<uint32_t, unsigned short, unsigned> t(addr_in.sin_addr.s_addr, addr_in.sin_port, m.get_sequence_num());
			
			requests_mtx.lock();
			requests.push(t);
			requests_mtx.unlock();
			requests_semaphore.release();
		}

		connections_mtx.unlock();
	}
}

unique_ptr<SecureSocket>Listening::accept() {
	// Esperar a que llegue algún SYN
	cout << "Esperando SYN..." << endl;
	requests_semaphore.acquire();

	requests_mtx.lock();
	auto request = requests.front();
	requests.pop();
	requests_mtx.unlock();
	
	// Enviar SYN ACK
	sockaddr_in addr{};
	addr.sin_family = AF_INET;
	addr.sin_addr.s_addr = get<0>(request);
	addr.sin_port = get<1>(request);
	
	Message m = Message::create_synack(get<2>(request) + 1);
	auto bytes = std::move(m).to_bytes();
	cout << "Enviando SYN ACK a " << ntohs(addr.sin_port) << endl;
	if (sendto(skt, (void *) bytes.data(), bytes.size(), 0, reinterpret_cast<const sockaddr *>(&addr), sizeof(sockaddr_in)) < 0)
		perror("send");

	cout << "SYN ACK enviado" << endl;

	shared_ptr<MessageQueue> msgq = make_shared<MessageQueue>();
	unique_ptr<Server> server = make_unique<Server>(skt, this, addr, msgq);
	server->start();

	connections_mtx.lock();
	connections.insert(pair(pair(get<0>(request), get<1>(request)), msgq));
	connections_mtx.unlock();

	return make_unique<SecureSocket>(move(server));
}

void Listening::disconnect(sockaddr_in addr) {
	connections_mtx.lock();
	connections.erase(connections.find(pair(addr.sin_addr.s_addr, addr.sin_port)));
	connections_mtx.unlock();
}

void Listening::close() {
	running.store(false);
    ::close(skt);

    if (reciever_thread.joinable())
        reciever_thread.join();
}