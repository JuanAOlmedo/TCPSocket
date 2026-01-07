#include "./state.h"
#include "../sockets.h"
#include "../messages/message.h"
#include <thread>
#include <optional>
#include <iostream>
#include <random>
#include <algorithm>
#include <chrono>

#define MTU 10

using namespace std;

Connected::Connected(int skt, sockaddr_in address)
        : out_queue(), send_stream(1), stream(1) {
	this->skt = skt;
	this->address = address;
	congestion_window.store(MTU);
};

Connected::Connected(int skt, sockaddr_in address, shared_ptr<MessageQueue> in_queue)
        : out_queue(), in_queue(move(in_queue)), send_stream(1), stream(1) {
	this->skt = skt;
	this->address = address;
	congestion_window.store(MTU);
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
		// hay mensajes para mandar o ya se envió un ACK hace menos de 500ms, no enviarlo.
		if (message->get_payload_length() == 0 && !message->is_urgent()) {
			// Esperar hasta 250 milisegundos para enviar el ACK
			optional<Message> next_message = out_queue.pop(250);

			// Si hay otro ACK para enviar, enviar solo ese como ACK
			// cumulativo para los dos
			if (next_message.has_value())
				message = next_message;
		}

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
		unsigned expected_seq_num = stream.get_expected_seq_num();
		for (unsigned i = 0; i <= messages_required; i++) {
			unsigned size = (i == messages_required) ? (data.second.size() - MTU * messages_required) : MTU;

			if (size > 0) {
				Message response(
					reinterpret_cast<uint8_t *>(data.second.data()) + i * MTU,
					size
				);
				response.set_sequence_num(data.first + i * MTU);
				response.set_ack_num(expected_seq_num);

				out_queue.push(response);
			}
		}

		if (last_byte_sent.load() < data.first + data.second.size())
			last_byte_sent.store(data.first + data.second.size());
	}
}

void Connected::processor() {
	unsigned timer = 1000;
	unsigned cwd = congestion_window.load();

	while (running.load()) {
		optional<Message> m = in_queue->pop(timer);

		if (m.has_value()) {
			if (m->is_ack()) {
				unsigned removed = send_stream.remove_until(m->get_ack_num());

				if (removed > 0) {
					cwd += removed;
					congestion_window.store(cwd);
					timer = 1000;

					auto [seq_num, bytes] = send_stream.read_first(cwd);

					unsigned lbs = last_byte_sent.load();
					if (lbs < seq_num + bytes.size()) {
						unsigned bytes_sent = lbs - seq_num;

						generate_messages({
							seq_num + bytes_sent, {bytes.begin() + bytes_sent, bytes.end()}
						});
					}
				}
			}

			if (m->get_payload_length() > 0) {
				auto [buffer, size] = m->get_payload();

				Message response(NULL, 0);

				unsigned expected_seq_num = stream.get_expected_seq_num();
				if (m->get_sequence_num() + size <= expected_seq_num) {
					// Si el paquete ya llegó antes, enviar el ACK inmediatamente
					response.set_urgent();
				} else {
					stream.write(m->get_sequence_num(), {buffer, buffer + size});

					// Si el paquete llena un agujero en el stream (el expected_seq_num
					// creció más de lo que debería solo con el paquete), enviar el ACK
					// inmediatamente
					expected_seq_num = stream.get_expected_seq_num();
					if (m->get_sequence_num() + size < expected_seq_num)
						response.set_urgent();
				}

				response.set_ack_num(expected_seq_num);
				response.set_sequence_num(send_stream.get_base());
				out_queue.push(response);
			}
		} else {
			// TIMEOUT
			if (cwd >= 2 * MTU) {
				cwd /= 2;
				congestion_window.store(cwd);
			}
			
			if (timer < 32000)
				timer *= 2;
			
			auto bytes = send_stream.read_first(MTU);

			if (last_byte_sent.load() < bytes.first + bytes.second.size())
				last_byte_sent.store(bytes.first + bytes.second.size());

			generate_messages(bytes);
		}
	}
}

int Connected::send(const void *buffer, size_t size) {
	auto bytes = reinterpret_cast<const uint8_t *>(buffer);

	send_stream.write({bytes, bytes + size});

	auto [seq_num, to_send] = send_stream.read_first(congestion_window.load());

	if (to_send.size() > 0) {
		unsigned bytes_sent = last_byte_sent.load() - seq_num;
		generate_messages({seq_num + bytes_sent, {to_send.begin() + bytes_sent, to_send.end()}});
	}

	send_stream.wait_for_empty(1000);

	return 0;
}

vector<uint8_t> Connected::recieve() {
	stream.wait_for_data();
	auto v = stream.read_first(100000);

	if (v.second.size() > 0)
		stream.remove_first(v.second.size());

	return v.second;
}