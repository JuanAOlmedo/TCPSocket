#include "secure_socket/logger/logger.hpp"

#include <chrono>
#include <fstream>

std::mutex Logger::mtx;

void Logger::event(std::string origin, std::string description) {
  std::unique_lock lock(mtx);
  std::ofstream log_file("events.log", std::ios::app);

  auto now = std::chrono::system_clock::now();

  // Obtener la hora en formato time_t
  auto time = std::chrono::system_clock::to_time_t(now);

  // Obtener los milisegundos
  auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
      now.time_since_epoch()
  ) % 1000;

  // Convertir a fecha y hora local
  std::tm* localTime = std::localtime(&time);

  log_file << "[" << origin << "] ";
  log_file << std::put_time(localTime, "%d/%m/%Y %H:%M:%S");
  log_file << '.' << std::setfill('0') << std::setw(3) << ms.count() << std::endl;

  log_file << description << std::endl;
}
