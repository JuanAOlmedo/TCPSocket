#include "secure_socket/state/client.h"
#include "secure_socket/state/listening.h"
#include "secure_socket/state/initialized.h"
#include "secure_socket/message/message.h"
#include "secure_socket/message/message_queue.h"
#include <iostream>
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
    // Enviar SYN con retries exponenciales
    uint8_t buffer[1024];
    sockaddr addr2{};
    socklen_t length = sizeof(sockaddr);
    int timeout = 1;
    bool connected = false;
    ssize_t recvd = 0;

    while (timeout <= 16 && recvd <= 0) {
        // Enviar SYN
        Message m = Message::create_syn(0);
        auto bytes = std::move(m).to_bytes();
        if (sendto(skt, bytes.data(), bytes.size(), 0,
                   reinterpret_cast<const sockaddr*>(&addr), sizeof(sockaddr_in)) < 0) {
            perror("send");
            throw std::runtime_error("Error enviando SYN");
        }

        // Configurar timeout en el socket
        struct timeval tv { .tv_sec = timeout, .tv_usec = 0 };
        setsockopt(skt, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));

        // Esperar SYN-ACK
        recvd = recvfrom(skt, buffer, MAX_PKT, 0, &addr2, &length);

        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            std::cerr << "Timeout esperando respuesta del servidor, reintentando en " << timeout << "s...\n";
            timeout *= 2;
        } else if (recvd < 0) {
            perror("recvfrom");
            throw std::runtime_error("Error esperando SYN-ACK");
        }
    }

    if (recvd <= 0) {
        throw std::runtime_error("No se pudo conectar: timeout esperando SYN-ACK");
    }

	sockaddr_in addr_in = *reinterpret_cast<sockaddr_in *>(&addr2);
	Message response = Message::from_bytes(buffer, recvd);

	// Validar SYN ACK
	if (response.get_payload_length() == 0 // Solo puede haber un header en el paquete
		 && response.is_syn() // Tiene que ser SYN
		 && response.is_ack() // Tiene que ser ACK
		 && response.get_ack_num() == 1
		 && addr_in.sin_port == addr.sin_port // Tiene que ser del receptor
		 && addr_in.sin_addr.s_addr == addr.sin_addr.s_addr) {
		auto client = make_unique<Client>(skt, addr);
		client->start();

		return client;
	}

	throw runtime_error("Error en la conexión");
}
