#include "secure_socket/secure_socket.hpp"
#include <arpa/inet.h>
#include <iostream>
#include <string>
#include <thread>
#include <atomic>
#include <regex>

using namespace std;

void receiver(SecureSocket* client, atomic<bool> &running, atomic<int> &turn, const string &nombre) {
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

string leer_ip(const string &prompt) {
    string ip;
    cout << prompt << ": ";
    cin >> ip;
    const regex patron_ip(R"(^((25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\.){3}(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)$)");

    while (!regex_match(ip, patron_ip)) {
        cout << "La IP no es válida: ";
        cin >> ip;
    }

    return ip;
}


int leer_puerto(const string &prompt) {
    int puerto;
    cout << prompt << ": ";
    cin >> puerto;
    while (puerto <= 0 || puerto > 65535) {
        cout << "El puerto tiene que estar en el rango 1-65535: ";
        cin >> puerto;
    }
    return puerto;
}

int main(int argc, char* argv[]) {
    const regex patron_ip(R"(^((25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)\.){3}(25[0-5]|2[0-4][0-9]|[01]?[0-9][0-9]?)$)");
    const regex patron_puerto(R"(^[0-9]{1,5}$)");

    if (argc < 3) {
        cerr << "Uso:\n"
             << "  " << argv[0] << " listen <puerto>\n"
             << "  " << argv[0] << " connect <ip> <puerto>\n";
        return 1;
    }

    string modo = argv[1];

    if (modo == "listen") {
        if (!regex_match(argv[2], patron_puerto) || stoi(argv[2]) <= 0 || stoi(argv[2]) > 65535) {
            cerr << "El puerto no es válido: " << argv[2] << "\n";
            return 1;
        }

        int puerto = stoi(argv[2]);

        SecureSocket skt;
        skt.bind("0.0.0.0", puerto);
        skt.listen();

        cout << "Esperando conexión...\n";
        unique_ptr<SecureSocket> client = skt.accept();

        atender(std::move(client), "Cliente");
    } else if (modo == "connect") {
        if (argc < 4) {
            cerr << "Uso: " << argv[0] << " connect <ip> <puerto>\n";
            return 1;
        }

        string ip = argv[2];
        if (!regex_match(ip, patron_ip)) {
            cerr << "La IP no es válida: " << ip << "\n";
            return 1;
        }

        if (!regex_match(argv[3], patron_puerto) || stoi(argv[3]) <= 0 || stoi(argv[3]) > 65535) {
            cerr << "El puerto no es válido: " << argv[3] << "\n";
            return 1;
        }

        int puerto = stoi(argv[3]);

        unique_ptr<SecureSocket> skt = make_unique<SecureSocket>();
        skt->bind("0.0.0.0", 0);
        skt->connect(ip, puerto);
        atender(std::move(skt), ip);
    } else {
        cerr << "Modo desconocido: " << modo << "\n"
             << "Uso:\n"
             << "  " << argv[0] << " listen <puerto>\n"
             << "  " << argv[0] << " connect <ip> <puerto>\n";
        return 1;
    }

    return 0;
}
