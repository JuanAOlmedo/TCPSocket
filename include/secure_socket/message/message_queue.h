#pragma once
#include <unistd.h>
#include <queue>
#include <mutex>
#include <vector>
#include <semaphore>
#include <optional>
#include "./message.h"

using namespace std;

class MessageQueue {
private:
	mutex mtx;
	counting_semaphore<> messages{0};
	queue<Message> msgq;
public:
	bool empty();
	Message pop();
	std::optional<Message> pop(unsigned time);
	void push(Message message);
};