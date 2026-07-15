#include "logger.hpp"
#include <cstdio>
#include <cstring>

Logger::Logger(LogLevel log_level, size_t log_size)
    : log_level(log_level), log_buffer_size(log_size) {
  log_buffer = new char[log_buffer_size];

  this->log_buffer[0] = 0;
  this->log_index = 0;
}

Logger::~Logger() { delete[] log_buffer; }

const char *Logger::getLevelName(LogLevel level) {
  return LogLevelNames[static_cast<uint8_t>(level)];
}

void Logger::set_log_level(LogLevel level) { log_level = level; }
LogLevel Logger::get_log_level() const { return log_level; }

void Logger::clear_log() {
  this->log_buffer[0] = 0;
  this->log_index = 0;
};

void Logger::dump_log() {
  if (!this->log_index)
    return;
  puts(this->log_buffer);
};

void Logger::log(const char *message) { this->log(LogLevel::Fatal, message); };

void Logger::log(LogLevel level, const char *message) {
  if (!this->is_log_level(level))
    return;

  const char *log_name = getLevelName(level);

  if (this->log_index + strlen(log_name) + strlen(message) + 3 >=
      log_buffer_size) {
    this->log_index = log_buffer_size;
    return;
  }

  strcpy(this->log_buffer + this->log_index, log_name);
  this->log_index += strlen(log_name);

  strcpy(this->log_buffer + this->log_index, message);
  this->log_index += strlen(message);

  // Add new line and null terminator
  this->log_buffer[this->log_index++] = '\r';
  this->log_buffer[this->log_index++] = '\n';
  this->log_buffer[this->log_index] = 0;
};

void Logger::logf(const char *message, ...) {
  va_list args;
  va_start(args, message);
  this->_logf(LogLevel::Fatal, message, args);
  va_end(args);
};

void Logger::logf(LogLevel level, const char *message, ...) {
  va_list args;
  va_start(args, message);
  this->_logf(level, message, args);
  va_end(args);
};

void Logger::_logf(LogLevel level, const char *message, va_list args) {
  if (!this->is_log_level(level))
    return;

  const char *log_name = getLevelName(level);

  // BUG: Calculating strlen before formatting message
  if (this->log_index + strlen(log_name) + strlen(message) + 3 >=
      log_buffer_size) {
    this->log_index = log_buffer_size;
    return;
  }

  strcpy(this->log_buffer + this->log_index, log_name);
  this->log_index += strlen(log_name);

  int result;
  result = vsnprintf(this->log_buffer + this->log_index,
                     log_buffer_size - this->log_index - 3, message, args);
  if (result <= 0)
    return;

  while (this->log_buffer[this->log_index] != 0) {
    this->log_index++;
  }

  // Add new line and null terminator
  this->log_buffer[this->log_index++] = '\r';
  this->log_buffer[this->log_index++] = '\n';
  this->log_buffer[this->log_index] = 0;
};

bool Logger::is_log_level(LogLevel level) { return level <= this->log_level; };
