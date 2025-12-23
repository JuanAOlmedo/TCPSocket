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
#include "../messages/message_queue.h"
#include <semaphore>
#include <tuple>

#define MAX_PKT 65536

class SecureSocket;

using namespace std;

class State {
protected:
	int skt;
	sockaddr_in address;
	unsigned send_base;
	unsigned expected_seq_num;
public:
	virtual void close();
	virtual void bind(const sockaddr_in addr);
	virtual void send(const void *buffer, size_t size);
	virtual void recieve();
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

class Listening: public State {
private:
	map<pair<uint32_t, unsigned short>, shared_ptr<DataStream>> connections;
	queue<tuple<uint32_t, unsigned short, unsigned>> requests;
	mutex requests_mtx;
	mutex connections_mtx;
	counting_semaphore<> requests_semaphore{0};
	void record();
public:
	Listening(int skt);
	unique_ptr<SecureSocket> accept() override;
	void disconnect(sockaddr_in addr);
};

class Connected: public State {
private:
	void record();
	virtual shared_ptr<DataStream> send_stream;
	virtual shared_ptr<DataStream> stream;
public:
	void send(const void *buffer, size_t size) override;
	void recieve() override;
};

class Server: public Connected {
private:
	Listening *parent;
public:
	void close() override;
	Server(int skt, Listening *parent, sockaddr_in address, shared_ptr<MessageQueue> msgq);
};

class Client: public Connected {
public:
	Client(int skt, sockaddr_in address);
};
