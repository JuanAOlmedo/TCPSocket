#pragma once
#include <unistd.h>
#include <queue>
#include <mutex>
#include <vector>
#include <semaphore>

#define ACK 0x1
#define SYN 0x2
#define FIN 0x4

struct header {
	uint16_t sequence_num;
	uint16_t ack_num;
	uint16_t flags;
};

using namespace std;

class Message {
private:
	uint16_t sequence_num;
	uint16_t ack_num;
	bool ack;
	bool syn;
	bool fin;
	bool urgent;
	uint8_t *payload;
	unsigned payload_length;
public:
	static Message create_synack(unsigned ack_num);
	static Message create_syn(unsigned seq_num);
	static Message from_bytes(uint8_t *data, unsigned length);

	Message(uint8_t *payload, unsigned length, bool is_ack, bool is_syn, bool is_fin, unsigned seq_num, unsigned ack_num);
	Message(uint8_t *payload, unsigned length);

	void set_payload(uint8_t *payload, unsigned length);
	void set_sequence_num(unsigned num);
	void set_ack_num(unsigned num);
	void set_ack(bool value);
	void set_syn(bool value);
	void set_fin(bool value);
	void set_urgent();

	bool is_ack();
	bool is_syn();
	bool is_fin();
	bool is_urgent();
	unsigned get_ack_num();
	unsigned get_sequence_num();
	pair<uint8_t *, unsigned> get_payload();
	unsigned get_payload_length();
	pair<uint8_t *, unsigned> to_bytes();
};

/*class MessageList {
private:

public:
	vector<Message> generate_ack();
	vector<Message> read_message();

};*/