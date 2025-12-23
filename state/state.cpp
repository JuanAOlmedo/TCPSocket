#include "./state.h"
#include "../sockets.h"
#include "../messages/message.h"
#include "../messages/message_queue.h"
#include <thread>

using namespace std;

void State::send(const void *buffer, size_t size) {
	Message m((uint8_t *) buffer, (unsigned) size);
	m.set_ack(true);
	m.set_sequence_num(send_base);
	send_base += (unsigned) size;
	m.set_ack_num(expected_seq_num);

	auto bytes = m.to_bytes();

	if (sendto(skt, (void *) bytes.first, bytes.second, 0, reinterpret_cast<const sockaddr *>(&address), sizeof(sockaddr_in)) < 0)
		perror("send");

	delete bytes.first;
}

void State::close() {
	::close(skt);
}


void State::bind(const sockaddr_in addr) {
	throw runtime_error("Ya está conectado o escuchando");
}

/*void State::send(const void *buffer, size_t size) {
	throw runtime_error("Conectar o escuchar antes");
}*/

void State::recieve() {
	throw runtime_error("Conectar o escuchar antes");
}

unique_ptr<State> State::listen() {
	throw runtime_error("Ya está conectado o escuchando");
}

unique_ptr<SecureSocket> State::accept() {
	throw runtime_error("Ya está conectado o escuchando");
}

unique_ptr<State> State::connect(const sockaddr_in addr) {
	throw runtime_error("Ya está conectado o escuchando");
}