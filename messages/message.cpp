#include "./message.h"
#include <memory.h>
#include <iostream>
#include "./data_stream.h"

using namespace std;

Message Message::create_syn(uint32_t seq_num) {
	Message m(NULL, 0, false, true, false, seq_num, 0, BUFF_SIZE);
	return m;
}

Message Message::create_synack(uint32_t ack_num) {
	Message m(NULL, 0, true, true, false, 0, ack_num, BUFF_SIZE);
	return m;
}

Message Message::from_bytes(uint8_t *data, unsigned length) {
	if (length < sizeof(header))
		throw runtime_error("Mensaje mal formado");
	header *hdr = reinterpret_cast<header *>(data);
	uint8_t *payload = data + sizeof(header);

	Message message(
		payload,
		length - sizeof(header),
		(hdr->flags & ACK) != 0,
		(hdr->flags & SYN) != 0,
		(hdr->flags & FIN) != 0,
		ntohl(hdr->sequence_num),
		ntohl(hdr->ack_num),
		ntohs(hdr->recieve_window)
	);

	return message;
}

Message::Message(uint8_t *payload, unsigned length, bool is_ack, bool is_syn, bool is_fin, uint32_t seq_num, uint32_t ack_num, uint16_t recieve_window)
	: payload_length(length),
      ack(is_ack),
      syn(is_syn),
      fin(is_fin),
      sequence_num(seq_num),
      ack_num(ack_num),
      recieve_window(recieve_window),
      urgent(false) {
	if (length > 0) {
		this->payload = new uint8_t[length];
		memcpy(this->payload, payload, length);
	} else
		this->payload = NULL;
}

Message::Message(uint8_t *payload, unsigned length)
	: payload_length(length),
      ack(false),
      syn(false),
      fin(false),
      sequence_num(0),
      ack_num(0),
      recieve_window(0),
      urgent(false) {
	if (length > 0) {
		this->payload = new uint8_t[length];
		memcpy(this->payload, payload, length);
	} else
		this->payload = nullptr;
}

Message::Message(const Message& other)
    : payload_length(other.payload_length),
      ack(other.ack),
      syn(other.syn),
      fin(other.fin),
      sequence_num(other.sequence_num),
      ack_num(other.ack_num),
      recieve_window(other.recieve_window),
      urgent(other.urgent) {
    if (other.payload) {
        payload = new uint8_t[payload_length];
        memcpy(payload, other.payload, payload_length);
    } else
        payload = nullptr;
}

Message& Message::operator=(const Message& other) {
    if (this == &other) return *this;

    delete[] payload;

    payload_length = other.payload_length;
	ack = other.ack;
	syn = other.syn;
	fin = other.fin;
	sequence_num = other.sequence_num;
	ack_num = other.ack_num;
	recieve_window = other.recieve_window;
	urgent = other.urgent;
    if (other.payload) {
        payload = new uint8_t[payload_length];
        memcpy(payload, other.payload, payload_length);
    } else
        payload = nullptr;

    return *this;
}

Message::Message(Message&& other) noexcept
    : payload(other.payload),
      payload_length(other.payload_length),
      ack(other.ack),
      syn(other.syn),
      fin(other.fin),
      sequence_num(other.sequence_num),
      ack_num(other.ack_num),
      recieve_window(other.recieve_window),
      urgent(other.urgent) {
    other.payload = nullptr;
    other.payload_length = 0;
}

Message& Message::operator=(Message&& other) noexcept {
	if (this == &other) return *this;

    delete[] payload;
    payload = other.payload;
    payload_length = other.payload_length;
	ack = other.ack;
	syn = other.syn;
	fin = other.fin;
	sequence_num = other.sequence_num;
	ack_num = other.ack_num;
	recieve_window = other.recieve_window;
	urgent = other.urgent;

    other.payload = nullptr;
    other.payload_length = 0;
    return *this;
}

Message::~Message() {
	delete[] payload;
}

void Message::set_payload(uint8_t *payload, unsigned length) {
	delete[] this->payload;

	if (length > 0) {
		this->payload = new uint8_t[length];
		memcpy(this->payload, payload, length);
	} else
		this->payload = nullptr;

	this->payload_length = length;
}

void Message::set_sequence_num(uint32_t num) {
	this->sequence_num = num;
}

void Message::set_ack_num(uint32_t num) {
	ack = true;
	this->ack_num = num;
}

void Message::set_recieve_window(uint16_t num) {
	this->recieve_window = num;
}

void Message::set_ack(bool value) {
	ack = value;
}

void Message::set_syn(bool value) {
	syn = value;
}

void Message::set_fin(bool value) {
	fin = value;
}

void Message::set_urgent() {
	urgent = true;
}

bool Message::is_ack() {
	return ack;
}

bool Message::is_syn() {
	return syn;
}

bool Message::is_fin() {
	return fin;
}

bool Message::is_urgent() {
	return urgent;
}

uint32_t Message::get_ack_num() {
	return ack_num;
}

uint32_t Message::get_sequence_num() {
	return sequence_num;
}

uint16_t Message::get_recieve_window() {
	return this->recieve_window;
}

pair<uint8_t *, unsigned> Message::get_payload() {
	return pair(payload, payload_length);
}

unsigned Message::get_payload_length() {
	return payload_length;
}

pair<uint8_t *, unsigned> Message::to_bytes() {
	uint8_t *bytes = new uint8_t[sizeof(header) + payload_length];
	header *hdr = reinterpret_cast<header *>(bytes);
	hdr->flags = ack | (syn << 1) | (fin << 2);
	hdr->sequence_num = htonl(sequence_num);
	hdr->ack_num = htonl(ack_num);
	hdr->recieve_window = htons(recieve_window);
	
	if (payload_length > 0)
		memcpy(bytes + sizeof(header), payload, payload_length);

	return pair(bytes, sizeof(header) + payload_length);

}