#include <string>
#include <mutex>

#define ENABLE_LOGGING
#define LOG_MESSAGES 0

class Logger {
private:
  static std::mutex mtx;

public:
  static void event(std::string origin, std::string description);
};
