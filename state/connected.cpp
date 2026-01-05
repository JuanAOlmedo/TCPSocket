#include "./state.h"
#include "../sockets.h"
#include "../messages/message.h"
#include <thread>
#include <optional>
#include <iostream>
#include <random>
#include <algorithm>


#define MTU 1460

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
	unsigned ack_sent_for = 0;
	unsigned last_byte_sent_l = 0;

	while (running.load()) {
		optional<Message> message = out_queue.pop(2000);

		// No enviar el mensaje con probablidad 0.2
		// para simular pérdida de paquetes.
		if (!message.has_value() || dist(gen) < 0.2)
			continue;

		// Si el mensaje no tiene cuerpo (es un ACK) y
		// hay mensajes para mandar o ya se envió un ACK, no enviarlo.
		unsigned expected_seq_num = stream.get_expected_seq_num();
		if (message->get_payload_length() == 0
			&& (!out_queue.empty() || ack_sent_for == expected_seq_num))
			continue;

		if (message->get_sequence_num() + message->get_payload_length() > last_byte_sent_l) {
			last_byte_sent_l = message->get_sequence_num() + message->get_payload_length();
			last_byte_sent.store(last_byte_sent_l);
		}

		ack_sent_for = expected_seq_num;
		message->set_ack_num(expected_seq_num);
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
		for (unsigned i = 0; i <= messages_required; i++) {
			unsigned size = (i == messages_required) ? (data.second.size() - MTU * messages_required) : MTU;

			if (size > 0) {
				Message response((uint8_t *) data.second.data() + i * MTU, size);
				response.set_sequence_num(data.first + i * MTU);

				out_queue.push(response);
			}
		}
	}
}

void Connected::processor() {
	unsigned timer = 1000;
	unsigned cwd = congestion_window.load();

	while (running.load()) {
		optional<Message> m = in_queue->pop(timer);

		if (m.has_value()) {
			cout << "Mensaje!" << endl;
			if (m->is_ack()) {
				send_stream.remove_until(m->get_ack_num());

				cwd += MTU;
				congestion_window.store(cwd);
				timer = 1000;

				auto [seq_num, bytes] = send_stream.read_first(cwd);

				if (bytes.size() > 0) {
					cout << last_byte_sent.load() << " " << seq_num << endl;
					unsigned bytes_sent = last_byte_sent.load() - seq_num;

					generate_messages({seq_num, {bytes.begin() + bytes_sent, bytes.end()}});
				}
			}

			if (m->get_payload_length() > 0) {
				auto [buffer, size] = m->get_payload();

				stream.write(m->get_sequence_num(), {buffer, buffer + size});

				Message response(NULL, 0);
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
	vector<uint8_t> packet(bytes, bytes + size);

	send_stream.write(packet);

	auto [seq_num, to_send] = send_stream.read_first(congestion_window.load());

	unsigned bytes_sent = last_byte_sent.load() - seq_num;

	generate_messages({seq_num, {to_send.begin() + bytes_sent, to_send.end()}});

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