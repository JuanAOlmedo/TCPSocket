#include "secure_socket/secure_socket.h"
#include <arpa/inet.h>
#include <iostream>
#include <string>
#include <thread>
#include <atomic>

using namespace std;

void receiver(SecureSocket* client, atomic<bool>& running, atomic<int>& turn, string nombre) {
    vector<uint8_t> v;
    while (running) {
        auto r = client->recieve();
        v.insert(v.end(), r.begin(), r.end());

        auto pos = find(v.begin(), v.end(), '\n');
        if (pos == v.end()) continue;

        string msg(v.begin(), pos);
        v.erase(v.begin(), pos + 1);

        // Borra la línea actual (donde está el '>') y mueve el cursor al inicio
        cout << "\33[2K\r";
        if (turn.load() != 1) {
            cout << "[" << nombre << "]:" << endl;
            turn.store(1);
        }
        // Vuelve a mostrar el prompt
        cout << msg << endl << "> " << flush;
    }
}

void sender(SecureSocket* client, atomic<bool>& running, atomic<int>& turn) {
    string s;
    getline(cin, s);
    while (running) {
        cout << "> " << flush;
        if (!getline(cin, s)) {
            running = false;
            break;
        }
        s.push_back('\n');
        // Borra la línea del prompt y muestra el mensaje enviado
        cout << "\33[1A\33[2K\r";
        if (turn.load() != 0) {
            cout << "[Tú]: " << endl;
            turn.store(0);
        }
        cout << s;
        client->send(s.data(), s.size());
    }
    running = false;
}

void atender(unique_ptr<SecureSocket> client, string nombre) {
    atomic<bool> running{true};
    atomic<int> turn{-1};

    thread recv_thread(receiver, client.get(), std::ref(running), std::ref(turn),nombre);
    sender(client.get(), std::ref(running), std::ref(turn));

    running = false;
    recv_thread.join();
}

int main() {
    sockaddr_in addr{};
    addr.sin_family = AF_INET;

    cout << "Ingrese 0 para ser el servidor, 1 para ser el cliente: ";
    int x;
    cin >> x;

    if (x == 0) {
        // --- SERVIDOR ---
        int puerto;
        cout << "Puerto en el que escuchar: ";
        cin >> puerto;

        addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        addr.sin_port = htons(puerto);

        SecureSocket skt;
        skt.bind(addr);
        skt.listen();
        unique_ptr<SecureSocket> client = skt.accept();
        atender(std::move(client), "Cliente");
    } else {
        // --- CLIENTE ---
        string ip;
        int puerto;
        cout << "IP del servidor: ";
        cin >> ip;
        cout << "Puerto del servidor: ";
        cin >> puerto;

        addr.sin_addr.s_addr = htonl(INADDR_ANY);
        addr.sin_port = htons(0); // Puerto local aleatorio: 0

        unique_ptr<SecureSocket> skt = make_unique<SecureSocket>();
        skt->bind(addr);

        // Dirección del servidor
        sockaddr_in server_addr{};
        server_addr.sin_family = AF_INET;
        inet_pton(AF_INET, ip.c_str(), &server_addr.sin_addr);
        server_addr.sin_port = htons(puerto);

        skt->connect(server_addr);

        atender(std::move(skt), ip);
    }

    return 0;
}
