#include "secure_socket/secure_socket.h"
#include <thread>
#include <memory>
#include <chrono>

using namespace std;

template<typename T>
pair<vector<T>, vector<T>> split(const vector<T>& v, const T& sep) {
    auto pos = find(v.begin(), v.end(), sep);
    if (pos == v.end())
        return {v, {}};

    vector<T> left(v.begin(), pos);         // [begin, pos)
    vector<T> right(pos + 1, v.end());      // (pos, end)

    return {std::move(left), std::move(right)};
}

void atender(unique_ptr<SecureSocket> client) {
	string s;
	vector<uint8_t> v;
	getline(cin, s);

	while (true) {
		cout << "> ";
		getline(cin, s);
		s.push_back('\n');

		client->send(s.data(), s.size());
		while (find(v.begin(), v.end(), '\n') == v.end()) {
			auto r = client->recieve();
			v.insert(v.end(), r.begin(), r.end());
		}

		auto [w, v2] = split(v, static_cast<uint8_t>('\n'));
		v = v2;

		for (auto i : w)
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
		atender(std::move(client));
	} else {
		unique_ptr<SecureSocket> skt = make_unique<SecureSocket>();
		addr.sin_port = htons(8085);

		skt->bind(addr);
		addr.sin_port = htons(8090);
		skt->connect(addr);

		atender(std::move(skt));
	}

	return 0;
}
