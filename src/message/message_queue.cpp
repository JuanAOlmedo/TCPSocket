#include "secure_socket/message/message_queue.hpp"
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

std::optional<Message> MessageQueue::pop(unsigned time) {
  chrono::milliseconds ms{time};

  if (!messages.try_acquire_for(ms))
    return nullopt;

  lock_guard lock(mtx);

  Message res = std::move(msgq.front());
  msgq.pop();

  return res;
}

void MessageQueue::push(Message message) {
  lock_guard lock(mtx);
  msgq.push(std::move(message));
  messages.release();
}

bool MessageQueue::empty() {
  // Cambiar por un chequeo de messages?
  lock_guard lock(mtx);
  return msgq.empty();
}
