#include "./state.h"
#include "../sockets.h"
#include "../messages/message.h"
#include <thread>
#include <optional>
#include <iostream>
#define MTU 1460

using namespace std;

Connected::Connected(int skt, sockaddr_in address)
        : stream(0), send_stream(0), out_queue() {
	this->skt = skt;
	this->address = address;
	congestion_window = MTU;
};

Connected::Connected(int skt, sockaddr_in address, shared_ptr<MessageQueue> in_queue)
        : stream(0), send_stream(0), out_queue(), in_queue(move(in_queue)) {
	this->skt = skt;
	this->address = address;
	congestion_window = MTU;
};

void Connected::sender() {
	while (running.load()) {
		optional<Message> message = out_queue.pop(2000);
		if (message.has_value()) {
			auto bytes = message->to_bytes();

			if (sendto(skt, (void *) bytes.first, bytes.second, 0, reinterpret_cast<const sockaddr *>(&address), sizeof(sockaddr_in)) < 0)
				perror("send");

			delete bytes.first;
		}
	}
}

void Connected::processor() {
	bool ack_arrived_since_last_send = false;
	while (running.load()) {
		optional<Message> m = in_queue->pop(1000);

		cout << "Procesando..." << endl;
		if (m.has_value()) {
			cout << "  Llegó paquete" << endl;
			if (m->is_ack()) {
				cout << "    Es ACK" << endl;
				ack_arrived_since_last_send = true;
				send_stream.remove_until(m->get_ack_num());
				congestion_window += MTU;
			}

			if (m->get_payload_length() > 0) {
				pair<uint8_t *, unsigned> payload = m->get_payload();
				vector<uint8_t> payload_bytes(payload.first, payload.first + payload.second);

				stream.write(m->get_sequence_num(), payload_bytes);

				if (expected_seq_num < m->get_sequence_num() + m->get_payload_length())
					expected_seq_num = m->get_sequence_num() + m->get_payload_length();

				Message response(NULL, 0);

				response.set_ack(true);
				response.set_sequence_num(send_stream.get_base());
				response.set_ack_num(expected_seq_num);

				out_queue.push(*m);
			}

			if (!ack_arrived_since_last_send) {
				pair<unsigned, vector<uint8_t>> data = send_stream.read_first(congestion_window);

				if (data.second.size() > 0) {
					ack_arrived_since_last_send = false;
					Message response((uint8_t *) data.second.data(), data.second.size());

					response.set_ack(true);
					response.set_sequence_num(data.first);
					response.set_ack_num(expected_seq_num);

					out_queue.push(response);
				}
			}
		} else {
			cout << "  Timeout!" << endl;
			congestion_window /= 2;
			pair<unsigned, vector<uint8_t>> data = send_stream.read_first(congestion_window);

			if (data.second.size() > 0) {
				ack_arrived_since_last_send = false;
				Message response((uint8_t *) data.second.data(), data.second.size());

				response.set_ack(true);
				response.set_sequence_num(data.first);
				response.set_ack_num(expected_seq_num);

				out_queue.push(response);
			}
		}
	}
}

void Connected::send(const void *buffer, size_t size) {
	auto bytes = reinterpret_cast<const uint8_t *>(buffer);
	vector<uint8_t> packet(bytes, bytes + size);

	send_stream.write(packet);
}

void Connected::recieve() {
	auto v = stream.read_first(2048);

	if (v.second.size() > 0) {
		stream.remove_first(v.second.size());

		for (auto i: v.second)
			cout << i;

		cout << endl;
	}
}