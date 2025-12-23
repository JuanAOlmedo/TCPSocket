#include "./message_queue.h"

using namespace std;

vector<uint8_t> MessageQueue::read() {
	mtx.lock_shared();
	vector<uint8_t> res = move(stream);
	mtx.unlock_shared();

	return res;
}

void MessageQueue::write(vector<uint8_t> bytes) {
	mtx.lock();
	stream.insert(stream.end(), bytes.cbegin(), bytes.cend());
	mtx.unlock();
}
