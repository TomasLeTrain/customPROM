#pragma once

#include "logger.hpp"
#include "pico/stdlib.h"
#include <stdarg.h>

#ifndef MAX_XMODEM_BLOCKSIZE
#define MAX_XMODEM_BLOCKSIZE 1024
#endif

enum class XMode : uint8_t { Original = 0, CRC };

typedef struct xmodem_config_t {
  bool use_crc;
  bool require_crc;
  bool use_escape;
  bool use_1k;
} XConfig;

class XMODEM {

public:
  XMODEM(Logger *logger);
  XMODEM(Logger *logger, const XConfig config);
  XMODEM(Logger *logger, XMode mode);
  ~XMODEM();

  void set_config(const XConfig config);
  XConfig get_config() const;

  void set_mode(XMode mode);

  void set_escaping(bool use_escape);
  bool get_escaping() const;

  void set_using_1k(bool use_1k);
  bool get_using_1k() const;


  void print_config();

  bool send(uint8_t *buffer, size_t size);
  bool send(uint8_t *buffer, size_t size, uint wait_timeout, uint read_timeout);

  size_t receive(uint8_t *buffer, size_t size);
  size_t receive(uint8_t *buffer, size_t size, uint wait_timeout,
                 uint read_timeout);

private:
  XConfig config;
  Logger *logger;

  // used by packet functions
  uint8_t packet_buffer[MAX_XMODEM_BLOCKSIZE];
  uint8_t header_buffer[2];
  uint8_t footer_buffer[2];
  size_t xmodem_send_blocksize;
  size_t xmodem_receive_blocksize;

  bool send_packet(uint8_t *buffer, size_t size, uint block);
  bool send_packet(uint8_t *buffer, size_t size, uint block, bool use_crc);
  bool send_packet(uint8_t *buffer, size_t size, uint block, bool use_crc,
                   uint timeout);
  bool send_packet(uint8_t *buffer, size_t size, uint block, bool use_crc,
                   uint timeout_us, uint8_t attempts);

  bool receive_packet(uint8_t *buffer, size_t size, uint block,
                      size_t receivedSize);
  bool receive_packet(uint8_t *buffer, size_t size, uint block,
                      size_t receivedSize, uint read_timeout,
                      uint wait_timeout);

  void abort();
  void abort(uint8_t count, uint timeout);

  uint16_t calculate_checksum(uint16_t checksum, uint8_t value);
  uint16_t calculate_checksum(uint16_t checksum, uint8_t value, bool use_crc);
};
