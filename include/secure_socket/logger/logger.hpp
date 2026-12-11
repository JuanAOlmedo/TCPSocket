#include <string>
#include <mutex>

#define ENABLE_LOGGING

class Logger {
private:
  static std::mutex mtx;

public:
  static void event(std::string origin, std::string description);
};
