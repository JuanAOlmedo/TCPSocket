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
#include <thread>
#include "../message/message.h"
#include <semaphore>
#include <tuple>
#include "../stream/data_stream.h"
#include "../message/message_queue.h"
#include "../congestion/congestion_controller.h"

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
	virtual unique_ptr<SecureSocket> accept();
	virtual unique_ptr<State> connect(const sockaddr_in addr);
};



