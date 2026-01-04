#include "./state.h"
#include "../sockets.h"
#include "../messages/message.h"
#include <thread>
#include <optional>
#include <iostream>
#include <random>

#define MTU 20

using namespace std;

Connected::Connected(int skt, sockaddr_in address)
        : stream(1), send_stream(1), out_queue() {
	this->skt = skt;
	this->address = address;
	expected_seq_num = 1;
	congestion_window = MTU;
};

Connected::Connected(int skt, sockaddr_in address, shared_ptr<MessageQueue> in_queue)
        : stream(1), send_stream(1), out_queue(), in_queue(move(in_queue)) {
	this->skt = skt;
	this->address = address;
	expected_seq_num = 1;
	congestion_window = MTU;
};

void Connected::sender() {
	random_device rd;
	mt19937 gen(rd());
	uniform_real_distribution<double> dist(0.0, 1.0);

	while (running.load()) {
		optional<Message> message = out_queue.pop(2000);

		// No enviar el mensaje con probablidad 0.2
		// para simular pérdida de paquetes.
		if (!message.has_value() || dist(gen) < 0.2)
			continue;

		// Si el mensaje no tiene cuerpo (es un ACK) y
		// hay mensajes para mandar, no enviarlo.
		if (message->get_payload_length() == 0 && !out_queue.empty())
			continue;

		message->set_ack_num(stream.get_expected_seq_num());
		auto bytes = message->to_bytes();

		int res = sendto(
			skt,
			reinterpret_cast<void *>(bytes.first), // Datos
			bytes.second, // Tamaño de datos
			0,
			reinterpret_cast<const sockaddr *>(&address), // Dirección
			sizeof(sockaddr_in)
		);
		
		if (res < 0)
			perror("send");

		delete bytes.first;
	}
}

void Connected::generate_messages(pair<unsigned, vector<uint8_t>> data) {
	if (data.second.size() > 0) {
		unsigned messages_required = data.second.size() / MTU;
		for (int i = 0; i <= messages_required; i++) {
			unsigned size = (i == messages_required) ? data.second.size() - MTU * messages_required : MTU;

			Message response((uint8_t *) data.second.data() + i * MTU, size);
			response.set_sequence_num(data.first);

			out_queue.push(response);
		}
	}
}

void Connected::processor() {
	unsigned timer = 1000;

	while (running.load()) {
		optional<Message> m = in_queue->pop(timer);

		if (m.has_value()) {
			if (m->is_ack()) {
				send_stream.remove_until(m->get_ack_num());

				congestion_window += MTU;
				timer = 1000;

				generate_messages(send_stream.read_first(congestion_window));
			}

			if (m->get_payload_length() > 0) {
				pair<uint8_t *, unsigned> payload = m->get_payload();
				vector<uint8_t> payload_bytes(payload.first, payload.first + payload.second);

				stream.write(m->get_sequence_num(), payload_bytes);

				Message response(NULL, 0);
				response.set_sequence_num(send_stream.get_base());

				out_queue.push(response);
			}
		} else {
			congestion_window /= 2;
			timer *= 2;

			generate_messages(send_stream.read_first(MTU));
		}
	}
}

int Connected::send(const void *buffer, size_t size) {
	auto bytes = reinterpret_cast<const uint8_t *>(buffer);
	vector<uint8_t> packet(bytes, bytes + size);

	unsigned seq_num = send_stream.write(packet);

	generate_messages({seq_num, packet});

	send_stream.wait_for_removal(1000);

	return (int) send_stream.get_base() - (int) seq_num;
}

vector<uint8_t> Connected::recieve() {
	stream.wait_for_data();
	auto v = stream.read_first(2048);

	if (v.second.size() > 0)
		stream.remove_first(v.second.size());

	return v.second;
}