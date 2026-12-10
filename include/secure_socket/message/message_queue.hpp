#pragma once
#include "./message.hpp"
#include <mutex>
#include <optional>
#include <queue>
#include <semaphore>
#include <unistd.h>

using namespace std;

// Implementa un monitor (en el sentido de la primitiva de concurrencia)
// para una cola de elementos de tipo Message.
class MessageQueue {
private:
  mutex mtx;
  counting_semaphore<> messages{0};
  queue<Message> msgq;

public:
  bool empty();
  void push(Message message);
  // Espera a que haya un mensaje disponible para devolverlo y borrarlo
  Message pop();
  // Espera hasta `time` milisegundos para obtener y borrar un mensaje.
  // Retorna nullopt si en ese tiempo no llegó ningún mensaje.
  optional<Message> pop(unsigned time);
};
