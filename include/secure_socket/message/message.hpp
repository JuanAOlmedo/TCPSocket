#pragma once
#include <cstdint>
#include <vector>

#define ACK 0x1
#define SYN 0x2
#define FIN 0x4

#define HEADER_SIZE 12

struct header {
  uint32_t sequence_num;
  uint32_t ack_num;
  uint16_t receive_window;
  uint16_t flags;
};

using namespace std;

// Representa un segmento TCP
class Message {
private:
  vector<uint8_t> payload;
  bool ack;
  bool syn;
  bool fin;
  uint32_t sequence_num;
  uint32_t ack_num;
  uint16_t receive_window;

  // No se incluye en el segmento, solo se usa para internamente
  // para inidcar que un mensaje tiene que enviarse inmediatamente.
  // No confundir con la flag Urgent de TCP.
  bool urgent;

public:
  static Message create_synack(uint32_t ack_num);
  static Message create_syn(uint32_t seq_num);
  static Message from_bytes(uint8_t *data, unsigned length);

  Message(const uint8_t *payload, unsigned length, bool is_ack, bool is_syn,
          bool is_fin, uint32_t seq_num, uint32_t ack_num,
          uint16_t receive_window);
  Message(const uint8_t *payload, unsigned length);

  void set_payload(const uint8_t *payload, unsigned length);
  void set_sequence_num(uint32_t num);
  void set_ack_num(uint32_t num);
  void set_receive_window(uint16_t num);
  void set_ack(bool value);
  void set_syn(bool value);
  void set_fin(bool value);
  void set_urgent();

  bool is_ack();
  bool is_syn();
  bool is_fin();
  bool is_urgent();
  uint32_t get_ack_num();
  uint32_t get_sequence_num();
  uint16_t get_receive_window();
  unsigned get_payload_length();

  // Obtiene el payload del segmento
  vector<uint8_t> get_payload() &&;
  // Obtiene el segmento como un vector de bytes.
  // Esto incluye el header, con números de secuencia, ventana de recepción
  // y flags, y el payload.
  vector<uint8_t> to_bytes() &&;
  // Obtiene un string que representa el mensaje.
  string to_s() const;
};
