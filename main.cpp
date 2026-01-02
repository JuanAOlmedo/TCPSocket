#include "./sockets.h"
#include <thread>
#include <memory>
#include <chrono>

using namespace std;

void atender(unique_ptr<SecureSocket> client) {
	string s;

	while (true) {
		cout << "> ";
		cin >> s;

		client->send(s.data(), s.size());
		auto v = client->recieve();
		for (auto i : v)
			cout << i;
		cout << endl;
	}
}

int main() {
	sockaddr_in addr{};
	addr.sin_family = AF_INET;
	addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	int x;
	cin >> x;
	if (x == 0) {
		SecureSocket skt;
		addr.sin_port = htons(8090);

		skt.bind(addr);
		skt.listen();
		unique_ptr<SecureSocket>client = skt.accept();
		atender(move(client));
	} else {
		unique_ptr<SecureSocket> skt = make_unique<SecureSocket>();
		addr.sin_port = htons(8085);

		skt->bind(addr);
		addr.sin_port = htons(8090);
		skt->connect(addr);

		atender(move(skt));
	}

	return 0;	
}
