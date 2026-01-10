#pragma once
#include <cstring>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <memory>
#include <map>
#include <queue>
#include <forward_list>
#include <mutex>
#include "../messages/message.h"
#include <semaphore>
#include <tuple>
#include "../messages/data_stream.h"
#include "../messages/message_queue.h"
#include "../messages/rtt_calculator.h"

#define MAX_PKT 65536

class SecureSocket;

using namespace std;

class State {
protected:
	int skt;
	sockaddr_in address;
public:
	virtual void close();
	virtual void bind(const sockaddr_in addr);
	virtual void send(const void *buffer, size_t size);
	virtual vector<uint8_t> recieve();
	virtual unique_ptr<State> listen();
	virtual unique_ptr<SecureSocket>accept();
	virtual unique_ptr<State> connect(const sockaddr_in addr);
};

class Initialized: public State {
public:
	Initialized(int skt);
	void bind(const sockaddr_in addr) override;
	unique_ptr<State> listen() override;
	unique_ptr<State> connect(const sockaddr_in addr) override;
};

class Connected: public State {
private:
	void generate_messages(pair<unsigned, vector<uint8_t>> data);
	pair<unsigned, vector<uint8_t>> take_bytes();
	void process_incoming_payload(uint8_t *buffer, unsigned size, unsigned seq_num);
	RTTCalculator rtt_calculator;
protected:
	MessageQueue out_queue;
	shared_ptr<MessageQueue> in_queue;
	DataStream send_stream, stream;
	thread sender_thread, processor_thread;
	atomic<unsigned> congestion_window{0}, last_byte_sent{1}, recieve_window{0};
	atomic<bool> running{true};

	void sender();
	void processor();
public:
	Connected(int skt, sockaddr_in address);
	Connected(int skt, sockaddr_in address, shared_ptr<MessageQueue> in_queue);
	void send(const void *buffer, size_t size) override;
	vector<uint8_t> recieve() override;
};

class Listening;

class Server: public Connected {
private:
	Listening *parent;
public:
	void start();
	void close() override;
	Server(int skt, Listening *parent, sockaddr_in address, shared_ptr<MessageQueue> in_queue);
};

class Client: public Connected {
private:
	thread reciever_thread;
	void reciever();
public:
	void start();
	void close() override;
	Client(int skt, sockaddr_in address);
};

class Listening: public State {
private:
	thread reciever_thread;
	map<pair<uint32_t, unsigned short>, shared_ptr<MessageQueue>> connections;
	queue<tuple<uint32_t, unsigned short, unsigned>> requests;
	mutex requests_mtx;
	mutex connections_mtx;
	counting_semaphore<> requests_semaphore{0};
	atomic<bool> running{true};
	void reciever();
public:
	void start();
	Listening(int skt);
	unique_ptr<SecureSocket> accept() override;
	void disconnect(sockaddr_in addr);
	void close() override;
};
