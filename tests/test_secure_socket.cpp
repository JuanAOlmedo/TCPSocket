#include "../external/catch2/catch_amalgamated.hpp"
#include "secure_socket/secure_socket.h"

#include <thread>
#include <chrono>
#include <cstring>

using namespace std;

static sockaddr_in localhost_addr(uint16_t port) {
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = htons(port);
    return addr;
}
/*
TEST_CASE("SecureSocket puede bindear y escuchar", "[SecureSocket]") {
    SecureSocket server;

    REQUIRE_NOTHROW(server.bind(localhost_addr(40000)));
    REQUIRE_NOTHROW(server.listen());
}

TEST_CASE("SecureSocket acepta una conexión entrante", "[SecureSocket][thread]") {
    SecureSocket server;
    server.bind(localhost_addr(40001));
    server.listen();

    unique_ptr<SecureSocket> accepted;

    thread server_thread([&] {
        accepted = server.accept();
    });

    this_thread::sleep_for(chrono::milliseconds(50));

    SecureSocket client;
    REQUIRE_NOTHROW(client.connect(localhost_addr(40001)));

    server_thread.join();

    REQUIRE(accepted != nullptr);
}

TEST_CASE("send y recieve transmiten datos correctamente", "[SecureSocket][thread]") {
    SecureSocket server;
    server.bind(localhost_addr(40002));
    server.listen();

    unique_ptr<SecureSocket> accepted;

    thread server_thread([&] {
        accepted = server.accept();
    });

    this_thread::sleep_for(chrono::milliseconds(50));

    SecureSocket client;
    client.connect(localhost_addr(40002));

    server_thread.join();

    REQUIRE(accepted);

    const char msg[] = "hola socket";
    client.send(msg, sizeof(msg));

    // esperar a que llegue
    this_thread::sleep_for(chrono::milliseconds(50));

    vector<uint8_t> received = accepted->recieve();

    REQUIRE(received.size() == sizeof(msg));
    REQUIRE(memcmp(received.data(), msg, sizeof(msg)) == 0);
}

TEST_CASE("send puede enviar buffers grandes", "[SecureSocket][thread]") {
    SecureSocket server;
    server.bind(localhost_addr(40004));
    server.listen();

    unique_ptr<SecureSocket> accepted;

    thread server_thread([&] {
        accepted = server.accept();
    });

    this_thread::sleep_for(chrono::milliseconds(50));

    SecureSocket client;
    client.connect(localhost_addr(40004));

    server_thread.join();

    vector<uint8_t> big(16 * 1024, 42);

    client.send(big.data(), big.size());

    this_thread::sleep_for(chrono::milliseconds(10000));

    vector<uint8_t> received = accepted->recieve();
    REQUIRE(received == big);
}*/

TEST_CASE("send puede enviar buffers más grandes que el del receptor", "[SecureSocket][thread]") {
    vector<uint8_t> recieved;
    vector<uint8_t> big(32 * 1024, 42);
    vector<uint8_t> big2(32 * 1024, 41);

    {
        SecureSocket server;
        unique_ptr<SecureSocket> accepted;

        server.bind(localhost_addr(40004));
        atomic<bool> running{true};
        server.listen();

        thread server_thread([&] {
            accepted = server.accept();
        	recieved = accepted->recieve();

        	while (running.load() && recieved.size() < 4 * 32 * 1024) {
        		auto v = accepted->recieve();
        		recieved.insert(recieved.end(), v.begin(), v.end());
        	}
        });

        this_thread::sleep_for(chrono::milliseconds(50));

        SecureSocket client;
        client.connect(localhost_addr(40004));

        client.send(big.data(), big.size());
        this_thread::sleep_for(chrono::milliseconds(2000));
        client.send(big2.data(), big2.size());
        this_thread::sleep_for(chrono::milliseconds(2000));
        client.send(big.data(), big.size());
        this_thread::sleep_for(chrono::milliseconds(2000));
        client.send(big2.data(), big2.size());

        unsigned count = 0;
        while (server_thread.joinable() && count < 20) {
        	this_thread::sleep_for(chrono::milliseconds(1000));
        	count++;
        }

        running.store(false);
        server_thread.join();

        big.insert(big.end(), big2.begin(), big2.end());
        big.insert(big.end(), big.begin(), big.end());
    }
    
    REQUIRE(recieved == big);
}
