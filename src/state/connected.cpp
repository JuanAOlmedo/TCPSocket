#include "secure_socket/state/connected.hpp"
#include "secure_socket/logger/logger.hpp"
#include "secure_socket/message/message.hpp"

#include <algorithm>
#include <optional>
#include <random>

using namespace std;

Connected::Connected(int skt, sockaddr_in address)
    : congestion_controller(), out_queue(), send_stream(1), stream(1) {
#ifdef ENABLE_LOGGING
  Logger::event("Connected, " + to_string((size_t)this),
                "Creando instancia con controlador de congestión " +
                    to_string((size_t)&congestion_controller) + ".");
#endif

  this->skt = skt;
  this->address = address;
};

Connected::Connected(int skt, sockaddr_in address,
                     shared_ptr<MessageQueue> in_queue)
    : congestion_controller(), out_queue(), in_queue(std::move(in_queue)),
      send_stream(1), stream(1) {
#ifdef ENABLE_LOGGING
  Logger::event("Connected, " + to_string((size_t)this),
                "Creando instancia con controlador de congestión " +
                    to_string((size_t)&congestion_controller) + ".");
#endif

  this->skt = skt;
  this->address = address;
};

void Connected::send(const void *buffer, size_t size) {
  auto bytes = reinterpret_cast<const uint8_t *>(buffer);

  send_stream.write({bytes, bytes + size});
  generate_messages(take_bytes());

  send_stream.wait_for_empty(1000);
}

vector<uint8_t> Connected::receive() {
  stream.wait_for_data();
  auto v = stream.read_first(BUFF_SIZE);

  if (v.second.size() > 0)
    stream.remove_first(v.second.size());

  return v.second;
}

void Connected::sender() {
  random_device rd;
  mt19937 gen(rd());
  uniform_real_distribution<double> dist(0.0, 1.0);

  while (running.load()) {
    optional<Message> message = out_queue.pop(2000);

    // No enviar el mensaje con probablidad 0.05
    // para simular pérdida de paquetes.
    if (!message.has_value() || dist(gen) < 0.05)
      continue;

    // Las siguientes líneas son una implementación de ACKs cumulativos.
    // Si el mensaje no tiene cuerpo (es un ACK) y no es urgente (no
    // fue disparado por retransmisión rápida), buscar otro ACK (o
    // cualquier mensaje) en la cola y reemplazarlo si existe.
    if (message->get_payload_length() == 0 && !message->is_urgent()) {
      // Esperar hasta 100 milisegundos por el siguiente ACK
      optional<Message> next_message =
          out_queue.pop(min(congestion_controller.get_rtt(), (unsigned)100));

      // Si hay otro ACK para enviar, enviar solo ese como ACK
      // cumulativo para los dos
      if (next_message.has_value())
        message = next_message;
    }

    // Registrar el paquete en el controlador de congestión si
    // tiene payload para calcular RTTs
    if (message->get_payload_length() > 0)
      congestion_controller.packet_sent(message->get_sequence_num());

#ifdef ENABLE_LOGGING
    Logger::event("Connected, " + to_string((size_t)this),
                  "Enviando mensaje:\n" + message->to_s());
#endif

    auto bytes = std::move(*message).to_bytes();

    int res = sendto(skt, bytes.data(), bytes.size(), 0,
                     reinterpret_cast<const sockaddr *>(&address),
                     sizeof(sockaddr_in));

    if (res < 0)
      perror("send");
  }
}

pair<unsigned, vector<uint8_t>> Connected::take_bytes() {
  auto [base, bytes] =
      send_stream.read_first(congestion_controller.get_max_sendable());

  unsigned lbs = last_byte_sent.load(), bytes_sent = lbs - base;

  if (bytes_sent < bytes.size())
    return {base + bytes_sent, {bytes.begin() + bytes_sent, bytes.end()}};

  return {0, {}};
}

void Connected::generate_messages(pair<unsigned, vector<uint8_t>> data) {
  auto [seq_num, bytes] = data;

  if (bytes.size() > 0) {
    // Partir el Buffer en segmentos de tamaño hasta MTU
    unsigned messages_required = bytes.size() / MTU,
             expected_seq_num = stream.get_expected_seq_num(),
             base = send_stream.get_base(),
             local_receive_window = BUFF_SIZE - (expected_seq_num - base),
             size = MTU;

    for (unsigned i = 0; i <= messages_required; i++) {
      if (i == messages_required)
        size = bytes.size() - MTU * messages_required;

      if (size > 0) {
        Message response(reinterpret_cast<uint8_t *>(bytes.data()) + i * MTU,
                         size,
                         true, // Es ACK
                         false, false, seq_num + i * MTU, expected_seq_num,
                         local_receive_window);
        out_queue.push(std::move(response));
      }
    }

    if (last_byte_sent.load() < seq_num + bytes.size())
      last_byte_sent.store(seq_num + bytes.size());
  }
}

void Connected::process_incoming_payload(const vector<uint8_t> &bytes,
                                         unsigned seq_num) {
  Message response(NULL, 0);

  unsigned expected_seq_num = stream.get_expected_seq_num();
  if (seq_num + bytes.size() <= expected_seq_num) {
    // Si el paquete ya había llegado antes, enviar el ACK inmediatamente
    response.set_urgent();
  } else {
    stream.write(seq_num, bytes);

    // Si el paquete llena un agujero en el stream (el expected_seq_num
    // creció más de lo que debería solo con el paquete), enviar el ACK
    // inmediatamente con la flag de urgente.
    expected_seq_num = stream.get_expected_seq_num();
    if (seq_num + bytes.size() < expected_seq_num)
      response.set_urgent();
  }

  unsigned base = send_stream.get_base();

  response.set_ack_num(expected_seq_num);
  response.set_sequence_num(base);
  response.set_receive_window(BUFF_SIZE - (expected_seq_num - base) - 1);

  out_queue.push(std::move(response));
}

void Connected::processor() {
  while (running.load()) {
    // Esperar que llegue un segmento hasta un máximo de tiempo determinado
    // por el timer
    optional<Message> m =
        in_queue->pop(congestion_controller.get_timer_value());

    // Si en ese tiempo llegó un mensaje
    if (m.has_value()) {
      if (m->is_ack()) {
        unsigned removed = send_stream.remove_until(m->get_ack_num());

        auto [can_send, fast_retransmit] = congestion_controller.ack_arrives(
            m->get_ack_num(), removed, m->get_receive_window());

        if (can_send) {
          // Si el controlador de congestión indica que se pueden mandar más
          // datos, enviar más datos según lo que se permita
          generate_messages(take_bytes());
        } else if (fast_retransmit) {
          // Si es necesaria una retransmisión rápida, enviar un segmento
          // con MTU bytes
          generate_messages(send_stream.read_first(MTU));
        }
      }

      if (m->get_payload_length() > 0)
        process_incoming_payload(std::move(*m).get_payload(),
                                 m->get_sequence_num());
    } else {
      // El tiempo terminó sin que llegaran mensajes
      auto [seq_num, buffer] = send_stream.read_first(MTU);

      if (buffer.size() > 0) {
        // Si había datos para enviar, ocurrió un TIMEOUT
        // Notificar al controlador de congestión y enviar el primer segmento
        congestion_controller.timeout();

        generate_messages({seq_num, buffer});
      }
    }
  }
}
