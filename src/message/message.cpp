#include "secure_socket/message/message.hpp"
#include "secure_socket/logger/logger.hpp"
#include "secure_socket/stream/data_stream.hpp"
#include <cstring>
#include <sstream>
#include <iomanip>
#include <cstdint>
#include <memory.h>

using namespace std;

Message Message::create_syn(uint32_t seq_num) {
  Message m(NULL, 0, false, true, false, seq_num, 0, BUFF_SIZE);
  return m;
}

Message Message::create_synack(uint32_t ack_num) {
  Message m(NULL, 0, true, true, false, 0, ack_num, BUFF_SIZE);
  return m;
}

Message Message::from_bytes(uint8_t *data, unsigned length) {
  if (length < HEADER_SIZE)
    throw std::runtime_error("Mensaje mal formado");

  auto read32 = [&](unsigned offset) {
    uint32_t v;
    std::memcpy(&v, data + offset, sizeof(v));
    return ntohl(v);
  };

  auto read16 = [&](unsigned offset) {
    uint16_t v;
    std::memcpy(&v, data + offset, sizeof(v));
    return ntohs(v);
  };

  uint32_t sequence_num = read32(0);
  uint32_t ack_num = read32(4);
  uint16_t receive_window = read16(8);
  uint16_t flags = read16(10);

  const uint8_t *payload = data + HEADER_SIZE;
  unsigned payload_len = length - HEADER_SIZE;

  return Message(payload, payload_len, (flags & ACK) != 0, (flags & SYN) != 0,
                 (flags & FIN) != 0, sequence_num, ack_num, receive_window);
}

Message::Message(const uint8_t *payload, unsigned length, bool is_ack,
                 bool is_syn, bool is_fin, uint32_t seq_num, uint32_t ack_num,
                 uint16_t receive_window)
    : payload(payload, payload + length), ack(is_ack), syn(is_syn), fin(is_fin),
      sequence_num(seq_num), ack_num(ack_num), receive_window(receive_window),
      urgent(false) {
#ifdef ENABLE_LOGGING
  Logger::event("Message",
                "Mensaje creado de tamaño " + to_string(length) + ".");
#endif
}

Message::Message(const uint8_t *payload, unsigned length)
    : payload({payload, payload + length}), ack(false), syn(false), fin(false),
      sequence_num(0), ack_num(0), receive_window(0), urgent(false) {}

void Message::set_payload(const uint8_t *payload, unsigned length) {
  this->payload = {payload, payload + length};
}

void Message::set_sequence_num(uint32_t num) { this->sequence_num = num; }

void Message::set_ack_num(uint32_t num) {
  ack = true;
  this->ack_num = num;
}

void Message::set_receive_window(uint16_t num) { this->receive_window = num; }

void Message::set_ack(bool value) { ack = value; }

void Message::set_syn(bool value) { syn = value; }

void Message::set_fin(bool value) { fin = value; }

void Message::set_urgent() { urgent = true; }

bool Message::is_ack() { return ack; }

bool Message::is_syn() { return syn; }

bool Message::is_fin() { return fin; }

bool Message::is_urgent() { return urgent; }

uint32_t Message::get_ack_num() { return ack_num; }

uint32_t Message::get_sequence_num() { return sequence_num; }

uint16_t Message::get_receive_window() { return this->receive_window; }

unsigned Message::get_payload_length() { return payload.size(); }

vector<uint8_t> Message::get_payload() && { return std::move(payload); }

vector<uint8_t> Message::to_bytes() && {
  vector<uint8_t> bytes;
  bytes.reserve(HEADER_SIZE + payload.size());

  auto push32 = [&](uint32_t v) {
    v = htonl(v);
    uint8_t *p = reinterpret_cast<uint8_t *>(&v);
    bytes.insert(bytes.end(), p, p + 4);
  };

  auto push16 = [&](uint16_t v) {
    v = htons(v);
    uint8_t *p = reinterpret_cast<uint8_t *>(&v);
    bytes.insert(bytes.end(), p, p + 2);
  };

  push32(sequence_num);
  push32(ack_num);
  push16(receive_window);
  push16(ack | (syn << 1) | (fin << 2));

  bytes.insert(bytes.end(), payload.begin(), payload.end());
  return bytes;
}

string Message::to_s() const {
  string res;

  res += "SYN = " + to_string(syn) + "\n";
  res += "ACK = " + to_string(ack) + "\n";
  res += "FIN = " + to_string(fin) + "\n";
  res += "seqnum = " + to_string(sequence_num) + "\n";
  res += "acknum = " + to_string(ack_num) + "\n";
  res += "recvw = " + to_string(receive_window) + "\n";
  res += "size = " + to_string(payload.size()) + "\n";

  #if LOG_MESSAGES > 0
  for (size_t i = 0; i < payload.size(); i++) {
    std::ostringstream ss;
    ss << std::uppercase << std::hex
       << std::setw(2) << std::setfill('0')
       << static_cast<int>(payload[i]);

    res += ss.str();
    res += i % 10 == 9 ? "\n" : " ";
  }
  #endif

  return res;
}
