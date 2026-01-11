#pragma once
#include "./state.h"

class Connected: public State {
private:
	void generate_messages(pair<unsigned, vector<uint8_t>> data);
	pair<unsigned, vector<uint8_t>> take_bytes();
	void process_incoming_payload(const vector<uint8_t> &bytes, unsigned seq_num);
	CongestionController congestion_controller;
protected:
	MessageQueue out_queue;
	shared_ptr<MessageQueue> in_queue;
	DataStream send_stream, stream;
	thread sender_thread, processor_thread;
	atomic<unsigned> last_byte_sent{1};
	atomic<bool> running{true};

	void sender();
	void processor();
public:
	Connected(int skt, sockaddr_in address);
	Connected(int skt, sockaddr_in address, shared_ptr<MessageQueue> in_queue);
	void send(const void *buffer, size_t size) override;
	vector<uint8_t> recieve() override;
};