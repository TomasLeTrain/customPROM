#include <cstdarg>
#include <cstddef>
#include <cstdint>

#define LOGLEVEL_COUNT 5
enum class LogLevel : uint8_t { Fatal = 0, Error, Warning, Info, Debug };

static const char *LogLevelNames[LOGLEVEL_COUNT] = {
    "[FATAL] ", "[ERROR] ", "[WARN] ", "[INFO] ", "[DEBUG] "};

class Logger {
public:
  Logger(LogLevel log_level = LogLevel::Error, size_t log_size = 16384);
  ~Logger();

  static const char *getLevelName(LogLevel level);

  void set_log_level(LogLevel level);
  LogLevel get_log_level() const;

  void clear_log();
  void dump_log();

  void log(const char *message);
  void log(LogLevel level, const char *message);
  void logf(const char *message, ...);
  void logf(LogLevel level, const char *message, ...);
  void _logf(LogLevel level, const char *message, va_list args);
  bool is_log_level(LogLevel level);

private:
  LogLevel log_level;
  char *log_buffer;
  size_t log_buffer_size;
  size_t log_index = 0;
};
