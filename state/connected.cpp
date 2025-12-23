#include "./state.h"
#include "../sockets.h"
#include "../messages/message.h"
#include "../messages/message_queue.h"
#include <thread>

using namespace std;

Connected::Connected(int skt, sockaddr_in address) {
	this->skt = skt;
	this->address = address;
	thread t(&Connected::record, this);
	t.detach();
}

void Connected::record() {
	int8_t buffer[MAX_PKT];
	sockaddr addr{};
	socklen_t length = sizeof(sockaddr);
	int recvd = recvfrom(skt, buffer, MAX_PKT, 0, &addr, &length);
	
	if (length < sizeof(sockaddr_in) || (addr.sa_family != AF_INET && addr.sa_family != AF_UNSPEC))
		return; // No es IPv4

	sockaddr_in addr_in = *reinterpret_cast<sockaddr_in *>(&addr);
	if (addr_in.sin_port != address.sin_port || addr_in.sin_addr.s_addr != address.sin_addr.s_addr)
		return; // No es del correcto

	for (int i = 0; i < recvd; i++)
		cout << buffer[i];
	cout << endl;

}

void State::send(const void *buffer, size_t size) {
	Message m((uint8_t *) buffer, (unsigned) size);
	m.set_ack(true);
	m.set_sequence_num(send_base);
	send_base += (unsigned) size;
	m.set_ack_num(expected_seq_num);

	auto bytes = m.to_bytes();

	if (sendto(skt, (void *) bytes.first, bytes.second, 0, reinterpret_cast<const sockaddr *>(&address), sizeof(sockaddr_in)) < 0)
		perror("send");

	delete bytes.first;
}

void Connected::send(const void *buffer, size_t size) {
	vector<uint8_t> packet(recvd);

	for (int i = 0; i < recvd; i++)
		packet[i] = buffer[i];
		
	send_stream->write(packet);
}

void Connected::recieve() {
	auto v = stream->read_first(2048);
	stream->remove(v.second.length());

	for (auto i: v.second)
		cout << i;

	cout << endl;
}