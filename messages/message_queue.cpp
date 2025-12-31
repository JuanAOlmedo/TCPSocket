#include "./message_queue.h"
#include <chrono>
#include <optional>

using namespace std;

Message MessageQueue::pop() {
	messages.acquire();

	lock_guard lock(mtx);
	Message res = msgq.front();
	msgq.pop();

	return res;
}

optional<Message> MessageQueue::pop(unsigned time) {
	chrono::milliseconds ms{time};

	if (messages.try_acquire_for(ms)) {
		lock_guard lock(mtx);
		Message res = msgq.front();
		msgq.pop();

		return res;
	}

	return nullopt;
}

void MessageQueue::push(Message message) {
	lock_guard lock(mtx);
	msgq.push(message);
	messages.release();
}

bool MessageQueue::empty() {
	// Cambiar por un chequeo de messages?
	lock_guard lock(mtx);
	return msgq.empty();
}