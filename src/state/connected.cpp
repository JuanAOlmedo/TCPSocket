#include "secure_socket/state/connected.h"
#include "secure_socket/secure_socket.h"
#include "secure_socket/message/message.h"
#include <thread>
#include <optional>
#include <iostream>
#include <random>
#include <algorithm>
#include <chrono>

using namespace std;

Connected::Connected(int skt, sockaddr_in address)
        : congestion_controller(), out_queue(), send_stream(1), stream(1) {
	this->skt = skt;
	this->address = address;
};

Connected::Connected(int skt, sockaddr_in address, shared_ptr<MessageQueue> in_queue)
        : congestion_controller(), out_queue(), in_queue(move(in_queue)), send_stream(1), stream(1) {
	this->skt = skt;
	this->address = address;
};

void Connected::sender() {
	random_device rd;
	mt19937 gen(rd());
	uniform_real_distribution<double> dist(0.0, 1.0);

	while (running.load()) {
		optional<Message> message = out_queue.pop(2000);

		// No enviar el mensaje con probablidad 0.05
		// para simular pérdida de paquetes.
		if (!message.has_value() || dist(gen) < 0.0)
			continue;

		// Si el mensaje no tiene cuerpo (es un ACK) y
		// hay mensajes para mandar o ya se envió un ACK hace menos de 500ms, no enviarlo.
		if (message->get_payload_length() == 0 && !message->is_urgent()) {
			// Esperar hasta 100 milisegundos para enviar el ACK
			optional<Message> next_message = out_queue.pop(
				min(congestion_controller.get_rtt(), (unsigned) 100)
			);

			// Si hay otro ACK para enviar, enviar solo ese como ACK
			// cumulativo para los dos
			if (next_message.has_value())
				message = next_message;
		}

		if (message->get_payload_length() > 0)
			congestion_controller.packet_sent(message->get_sequence_num());

		auto bytes = move(*message).to_bytes();

		int res = sendto(
			skt,
			reinterpret_cast<void *>(bytes.data()), // Datos
			bytes.size(), // Tamaño de datos
			0,
			reinterpret_cast<const sockaddr *>(&address), // Dirección
			sizeof(sockaddr_in)
		);
		
		if (res < 0)
			perror("send");
	}
}

pair<unsigned, vector<uint8_t>> Connected::take_bytes() {
	auto [base, bytes] = send_stream.read_first(
		congestion_controller.get_max_sendable()
	);

	unsigned lbs = last_byte_sent.load(),
			 bytes_sent = lbs - base;

	if (bytes_sent < bytes.size())
		return {base + bytes_sent, {bytes.begin() + bytes_sent, bytes.end()}};

	return {0, {}};
}

void Connected::generate_messages(pair<unsigned, vector<uint8_t>> data) {
	auto [seq_num, bytes] = data;

	if (bytes.size() > 0) {
		// Partir el Buffer en segmentos de tamaño hasta MTU
		unsigned messages_required = bytes.size() / MTU,
		         expected_seq_num = stream.get_expected_seq_num(),
		         base = send_stream.get_base(),
		         local_recieve_window = BUFF_SIZE - (expected_seq_num - base),
		         size = MTU;

		for (unsigned i = 0; i <= messages_required; i++) {
			if (i == messages_required) 
				size = bytes.size() - MTU * messages_required;

			if (size > 0) {
				Message response(
					reinterpret_cast<uint8_t *>(bytes.data()) + i * MTU,
					size,
					true, // Es ACK
					false,
					false,
					seq_num + i * MTU,
					expected_seq_num,
					local_recieve_window
				);
				out_queue.push(move(response));
			}
		}

		if (last_byte_sent.load() < seq_num + bytes.size())
			last_byte_sent.store(seq_num + bytes.size());
	}
}

void Connected::process_incoming_payload(const vector<uint8_t> &bytes, unsigned seq_num) {
	Message response(NULL, 0);

	unsigned expected_seq_num = stream.get_expected_seq_num();
	if (seq_num + bytes.size() <= expected_seq_num) {
		// Si el paquete ya llegó antes, enviar el ACK inmediatamente
		response.set_urgent();
	} else {
		stream.write(seq_num, bytes);

		// Si el paquete llena un agujero en el stream (el expected_seq_num
		// creció más de lo que debería solo con el paquete), enviar el ACK
		// inmediatamente
		expected_seq_num = stream.get_expected_seq_num();
		if (seq_num + bytes.size() < expected_seq_num)
			response.set_urgent();
	}

	unsigned base = send_stream.get_base();

	response.set_ack_num(expected_seq_num);
	response.set_sequence_num(base);
	response.set_recieve_window(BUFF_SIZE - (expected_seq_num - base));

	out_queue.push(move(response));
}

void Connected::processor() {
	while (running.load()) {
		// Esperar que llegue un segmento hasta un máximo de tiempo determinado
		// por el timer
		optional<Message> m = in_queue->pop(congestion_controller.get_timer_value());

		// Si en ese tiempo llegó un mensaje
		if (m.has_value()) {
			if (m->is_ack()) {
				unsigned removed = send_stream.remove_until(m->get_ack_num());

				congestion_controller.ack_arrives(m->get_ack_num(), removed, m->get_recieve_window());

				if (removed > 0) {
					// Si el ACK es nuevo (generó que se eliminen bytes del
					// stream de envío), enviar más datos según lo que se permita
					generate_messages(take_bytes());
				} else if (congestion_controller.fast_retransmission_necessary()) {
					cout << "D";
					// Si es necesaria una retransmisión rápida, enviar un segmento
					// con MTU bytes
					generate_messages(send_stream.read_first(MTU));
				}
			}

			if (m->get_payload_length() > 0)
				process_incoming_payload(move(*m).get_payload(), m->get_sequence_num());
		} else {
			// El tiempo terminó sin que llegaran mensajes
			auto [seq_num, buffer] = send_stream.read_first(MTU);

			if (buffer.size() > 0) {
				// Si había datos para enviar, ocurrió un TIMEOUT
				// Notificar al controlador de congestión y enviar el primer segmento
				congestion_controller.timeout();

				generate_messages({seq_num, buffer});
			}
		}
	}
}

void Connected::send(const void *buffer, size_t size) {
	auto bytes = reinterpret_cast<const uint8_t *>(buffer);

	send_stream.write({bytes, bytes + size});
	generate_messages(take_bytes());

	send_stream.wait_for_empty(1000);
}

vector<uint8_t> Connected::recieve() {
	stream.wait_for_data();
	auto v = stream.read_first(BUFF_SIZE);

	if (v.second.size() > 0)
		stream.remove_first(v.second.size());

	return v.second;
}