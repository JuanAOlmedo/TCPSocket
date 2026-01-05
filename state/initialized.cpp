#include "./state.h"
#include "../sockets.h"
#include "../messages/message.h"
#include "../messages/message_queue.h"
#include <thread>

using namespace std;

Initialized::Initialized(int skt) {
	this->skt = skt;
}

void Initialized::bind(const sockaddr_in addr) {
	::bind(skt, reinterpret_cast<const sockaddr *>(&addr), sizeof(sockaddr_in));	
}

unique_ptr<State> Initialized::listen() {
	auto socket = make_unique<Listening>(skt);
	socket->start();
	return socket;
}

unique_ptr<State> Initialized::connect(const sockaddr_in addr) {
	// Enviar SYN
	Message m = Message::create_syn(0);
	auto bytes = m.to_bytes();
	if (sendto(skt, (void *) bytes.first, bytes.second, 0, reinterpret_cast<const sockaddr *>(&addr), sizeof(sockaddr_in)) < 0)
		perror("send");

	delete bytes.first;

	uint8_t buffer[1024];
	sockaddr addr2{};
	socklen_t length = sizeof(sockaddr);

	// Esperar SYN ACK
	cout << "Recibiendo SYN ACK..." << endl;
	size_t recvd = recvfrom(skt, buffer, MAX_PKT, 0, &addr2, &length);

	sockaddr_in addr_in = *reinterpret_cast<sockaddr_in *>(&addr2);
	Message response = Message::from_bytes(buffer, recvd);

	// Validar SYN ACK
	if (response.get_payload_length() == 0 // Solo puede haber un header en el paquete
		 && response.is_syn() // Tiene que ser SYN
		 && response.is_ack() // Tiene que ser ACK
		 && response.get_ack_num() == 1
		 && addr_in.sin_port == addr.sin_port // Tiene que ser del receptor
		 && addr_in.sin_addr.s_addr == addr.sin_addr.s_addr) {
		cout << "Conectado" << endl;
		auto client = make_unique<Client>(skt, addr);
		client->start();
		return client;
	}

	throw runtime_error("Error en la conexión");
}