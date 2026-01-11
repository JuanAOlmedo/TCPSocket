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
	uint32_t sequence_num;
	uint32_t ack_num;
	uint16_t recieve_window;
	uint16_t flags;
};

using namespace std;

class Message {
private:
	uint8_t *payload;
	unsigned payload_length;
	bool ack;
	bool syn;
	bool fin;
	uint32_t sequence_num;
	uint32_t ack_num;
	uint16_t recieve_window;
	bool urgent;
public:
	static Message create_synack(uint32_t ack_num);
	static Message create_syn(uint32_t seq_num);
	static Message from_bytes(uint8_t *data, unsigned length);

	Message(uint8_t *payload, unsigned length, bool is_ack, bool is_syn, bool is_fin, uint32_t seq_num, uint32_t ack_num, uint16_t recieve_window);
	Message(uint8_t *payload, unsigned length);
	Message(const Message& other);
	Message& operator=(const Message& other);
	Message(Message&& other) noexcept;
	Message& operator=(Message&& other) noexcept;
	~Message();

	void set_payload(uint8_t *payload, unsigned length);
	void set_sequence_num(uint32_t num);
	void set_ack_num(uint32_t num);
	void set_recieve_window(uint16_t num);
	void set_ack(bool value);
	void set_syn(bool value);
	void set_fin(bool value);
	void set_urgent();

	bool is_ack();
	bool is_syn();
	bool is_fin();
	bool is_urgent();
	uint32_t get_ack_num();
	uint32_t get_sequence_num();
	uint16_t get_recieve_window();
	pair<uint8_t *, unsigned> get_payload();
	unsigned get_payload_length();
	pair<uint8_t *, unsigned> to_bytes();
};
