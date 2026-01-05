#include "../external/catch2/catch_amalgamated.hpp"
#include "../sockets.h"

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
    int sent = client.send(msg, sizeof(msg));

    // esperar a que llegue
    this_thread::sleep_for(chrono::milliseconds(50));

    vector<uint8_t> received = accepted->recieve();

    REQUIRE(received.size() == sizeof(msg));
    REQUIRE(memcmp(received.data(), msg, sizeof(msg)) == 0);
}

/*TEST_CASE("recieve devuelve vacío si no hay datos", "[SecureSocket]") {
    SecureSocket server;
    server.bind(localhost_addr(40003));
    server.listen();

    unique_ptr<SecureSocket> accepted;

    thread t([&] {
        accepted = server.accept();
    });

    this_thread::sleep_for(chrono::milliseconds(50));

    SecureSocket client;
    client.connect(localhost_addr(40003));

    t.join();

    REQUIRE(accepted);

    vector<uint8_t> data = accepted->recieve();
    REQUIRE(data.empty());
}*/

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
    cout << "OK!";
    REQUIRE(received == big);
}
