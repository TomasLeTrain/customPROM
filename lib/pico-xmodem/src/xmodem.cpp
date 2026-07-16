#include "xmodem.hpp"

#include <cstdint>
#include <cstdlib>
#include <pico/stdio.h>
#include <stdio.h>
#include <string.h>

const uint8_t XMODEM_SOH = 0x01;
const uint8_t XMODEM_STX = 0x02;
const uint8_t XMODEM_EOT = 0x04;
const uint8_t XMODEM_ACK = 0x06;
const uint8_t XMODEM_BS = 0x08;
const uint8_t XMODEM_DLE = 0x10;
const uint8_t XMODEM_NAK = 0x15;
const uint8_t XMODEM_CAN = 0x18;
const uint8_t XMODEM_SUB = 0x1a;
const uint8_t XMODEM_CRC = 'C';

XMODEM::XMODEM(Logger *logger) {
  // Setup log buffer
  this->logger = logger;

  // Reset config
  bzero(&this->config, sizeof(this->config));
}

XMODEM::XMODEM(Logger *logger, const XConfig config) : XMODEM(logger) {
  this->set_config(config);
};

XMODEM::XMODEM(Logger *logger, XMode mode) : XMODEM(logger) {
  bzero(&this->config, sizeof(this->config));
  this->set_mode(mode);
}

XMODEM::~XMODEM() {}

// Configuration

void XMODEM::set_config(const XConfig config) {
  bcopy(&config, &this->config, sizeof(this->config));
}

XConfig XMODEM::get_config() const { return this->config; }

void XMODEM::set_mode(XMode mode) {
  switch (mode) {
  case XMode::CRC:
    this->config.use_crc = true;
    this->config.require_crc = true;
    this->config.use_escape = false;
    break;
  default:
    this->config.use_crc = false;
    this->config.require_crc = false;
    this->config.use_escape = false;
    break;
  }
}

void XMODEM::set_escaping(bool use_escape) {
  this->config.use_escape = use_escape;
}

bool XMODEM::get_escaping() const { return this->config.use_escape; };

void XMODEM::set_using_1k(bool use_1k) { this->config.use_1k = use_1k; }
bool XMODEM::get_using_1k() const { return this->config.use_1k; }

void XMODEM::print_config() {
  printf("Serial protocol: XMODEM+CRC\r\n");
  printf("\tSend Block size: %d bytes\r\n", xmodem_send_blocksize);
  printf("\tCRC: %s\r\n", this->config.use_crc ? "on" : "off");
  if (this->config.use_crc)
    printf("\tCRC Required: %s\r\n", this->config.require_crc ? "yes" : "no");
  printf("\tEscaping: %s\r\n", this->config.use_escape ? "on" : "off");
  printf("\r\n");
}
// Send

bool XMODEM::send(uint8_t *buffer, size_t size) {
  return this->send(buffer, size, 30000, 10000);
}

bool XMODEM::send(uint8_t *buffer, size_t size, uint wait_timeout,
                  uint read_timeout) {
  bool use_crc = false;
  bool result = true;
  int c;
  uint i;

  if (config.use_1k)
    xmodem_send_blocksize = 1024;
  else
    xmodem_send_blocksize = 128;

  // Indicate start of transmission and determine CRC mode
  absolute_time_t timeout = make_timeout_time_ms(wait_timeout);
  while (true) {
    if (absolute_time_diff_us(timeout, get_absolute_time()) > 0) {
      logger->log(LogLevel::Warning, "Timeout");
      result = false;
      break;
    }

    c = stdio_getchar_timeout_us(read_timeout);
    if (c == PICO_ERROR_TIMEOUT)
      continue;

    if (c == XMODEM_CRC) {
      use_crc = true;
      logger->log(LogLevel::Info, "CRC enabled");
      break;
    } else if (c == XMODEM_NAK) {
      if (this->config.use_crc && this->config.require_crc) {
        logger->log("Host must be configured for CRC-16");
        result = false;
        break;
      }
      use_crc = false;
      logger->log(LogLevel::Info, "CRC disabled");
      break;
    } else if (c != XMODEM_BS) {
      logger->logf(LogLevel::Info,
                   "Unexpected character %02X received - expected %02X or %02X",
                   c, XMODEM_CRC, XMODEM_NAK);
    }
  }

  // Send data packets
  if (result) {
    for (i = 0; (i + 1) * xmodem_send_blocksize <= size; i++) {
      if (!this->send_packet(buffer, size, i, use_crc, read_timeout)) {
        logger->log(LogLevel::Warning, "Packet transmission failed");
        result = false;
        break;
      }
    }
  }

  // Indicate end of file
  if (result) {
    i = 0;
    putchar(XMODEM_EOT);
    do {
      c = stdio_getchar_timeout_us(read_timeout);
      if (c != PICO_ERROR_TIMEOUT) {
        if (c == XMODEM_ACK) {
          break;
        } else if (c == XMODEM_CAN &&
                   stdio_getchar_timeout_us(read_timeout) == XMODEM_CAN) {
          result = false;
          break;
        } else { // c == XMODEM_NAK
          putchar(XMODEM_EOT);
        }
      }
    } while (++i < 2000);
    if (i >= 2000) {
      logger->log(LogLevel::Error, "EOT Timeout");
      result = false;
    }
  }

  if (!result)
    this->abort();

  return result;
}

bool XMODEM::send_packet(uint8_t *buffer, size_t size, uint block) {
  return this->send_packet(buffer, size, block, this->config.use_crc);
}

bool XMODEM::send_packet(uint8_t *buffer, size_t size, uint block,
                         bool use_crc) {
  return this->send_packet(buffer, size, block, use_crc, 1000);
}

bool XMODEM::send_packet(uint8_t *buffer, size_t size, uint block, bool use_crc,
                         uint timeout_us) {
  return this->send_packet(buffer, size, block, use_crc, timeout_us, 10);
}

bool XMODEM::send_packet(uint8_t *buffer, size_t size, uint block, bool use_crc,
                         uint timeout_us, uint8_t attempts) {
  size_t start = block * xmodem_send_blocksize;
  if (start > size) {
    logger->log(LogLevel::Fatal, "Packet index in excess of data");
    return false;
  }

  size_t end = (block + 1) * xmodem_send_blocksize;
  if (end > size)
    end = size;
  size_t len = end - start;

  logger->logf(LogLevel::Debug, "Sending packet %d: %04X-%04X", block + 1,
               start, end);

  memcpy(packet_buffer, buffer + start, len);

  if (len < xmodem_send_blocksize) {
    // Pad packet with SUB
    memset(packet_buffer + len, XMODEM_SUB, xmodem_send_blocksize - len);
  }

  int c;
  uint16_t checksum;
  size_t i;
  bool result = false;
  for (uint8_t attempt = 0; attempt < attempts; attempt++) {
    // Block header
    if (config.use_1k) {
      putchar(XMODEM_STX);
    } else {
      putchar(XMODEM_SOH);
    }

    putchar(uint8_t(block + 1));
    putchar(0xff ^ uint8_t(block + 1));

    // Send bytes and calculate checksum
    checksum = 0;
    for (i = 0; i < xmodem_send_blocksize; i++) {
      c = packet_buffer[i];
      putchar(c);
      checksum = calculate_checksum(checksum, c, use_crc);
    }

    // Send checksum
    if (use_crc)
      putchar((uint8_t)(checksum >> 8));
    putchar((uint8_t)checksum);
    if (use_crc) {
      logger->logf(LogLevel::Debug, "Checksum for packet: %04X", checksum);
    } else {
      logger->logf(LogLevel::Debug, "Checksum for packet: %02X",
                   checksum & 0xff);
    }

    // Handle response
    // TODO: handle packet timing out
    c = stdio_getchar_timeout_us(timeout_us);
    if (c == PICO_ERROR_TIMEOUT) {
      logger->log(LogLevel::Error, "Packet response timed out");
    } else if (c == XMODEM_ACK) {
      result = true;
      break;
    } else if (c == XMODEM_CAN &&
               stdio_getchar_timeout_us(timeout_us) == XMODEM_CAN) {
      logger->log("Transmission cancelled by host");
      break;
    } else if (c != XMODEM_NAK) {
      logger->logf(LogLevel::Debug, "Unknown response %02X, retrying packet %d",
                   c, block + 1);
    }

    logger->logf(LogLevel::Debug, "Retrying packet %d", block + 1);
  }

  if (!result)
    logger->logf(LogLevel::Info, "Failed to deliver packet %d", block + 1);

  return result;
}

// Receive

size_t XMODEM::receive(uint8_t *buffer, size_t size) {
  return this->receive(buffer, size, 3000000, 10000);
}

size_t XMODEM::receive(uint8_t *buffer, size_t size, uint wait_timeout,
                       uint read_timeout) {
  size_t receivedSize = 0;
  uint block = 0;
  bool error = false;
  int c;

  // Transmission loop
  while (true) {
    if (block == 0) {
      // Indicate ready to receive
      if (this->config.use_crc) {
        putchar(XMODEM_BS);
        putchar(XMODEM_CRC);
      } else {
        putchar(XMODEM_NAK);
      }
    }

    // TODO: Max attempts
    c = stdio_getchar_timeout_us(wait_timeout);
    if (c == PICO_ERROR_TIMEOUT)
      continue;

    if (c == XMODEM_EOT) {
      logger->log(LogLevel::Info, "EOT => ACK");
      putchar(XMODEM_ACK);
      break;
    } else if (c == XMODEM_CAN) {
      logger->log(LogLevel::Info, "CAN => ACK");
      putchar(XMODEM_ACK);
      error = true;
      break;
    } else if (c == XMODEM_SOH) {
      logger->logf(LogLevel::Debug, "Got SOH for packet %d", block + 1);
      // set packet len
      xmodem_receive_blocksize = 128;
    } else if (c == XMODEM_STX) {
      logger->logf(LogLevel::Debug, "Got STX for packet %d", block + 1);
      // set packet len
      xmodem_receive_blocksize = 1024;
    } else {
      logger->logf(
          LogLevel::Info,
          "Unexpected character %02X received, expected SOH, STX or EOT", c);
      continue;
    }

    if (receivedSize + xmodem_receive_blocksize > size) {
      logger->log(LogLevel::Debug, "Transmission exceeds maximum size");
      this->abort();
      error = true;
      break;
    }

    if (this->receive_packet(buffer, size, block, receivedSize)) {
      block++;
      receivedSize += xmodem_receive_blocksize;
    }
  }

  if (block == 0 || error)
    logger->log(LogLevel::Warning, "Failed to receive data");

  return !error ? receivedSize : 0;
}

bool XMODEM::receive_packet(uint8_t *buffer, size_t size, uint block,
                            size_t receivedSize) {
  return this->receive_packet(buffer, size, block, receivedSize, 10000, 100000);
}

bool XMODEM::receive_packet(uint8_t *buffer, size_t size, uint block,
                            size_t receivedSize, uint read_timeout,
                            uint wait_timeout) {
  // BUG: Support partial block?
  if (receivedSize + xmodem_receive_blocksize > size) {
    logger->log(LogLevel::Fatal, "Packet index in excess of data buffer");
    return false;
  }

  size_t i;

  // Get packet header (block index)
  int c;
  for (i = 0; i < 2; i++) {
    c = stdio_getchar_timeout_us(i == 0 ? wait_timeout : read_timeout);
    if (c == PICO_ERROR_TIMEOUT) {
      putchar(XMODEM_NAK);
      return false;
    }

    header_buffer[i] = (uint8_t)c;
  }

  // Receive packet and calculate checksum
  bool result = true;
  uint16_t checksum = 0;
  bool escape = false;
  i = 0;
  while (i < xmodem_receive_blocksize) {
    c = stdio_getchar_timeout_us(read_timeout);
    if (c == PICO_ERROR_TIMEOUT) {
      result = false;
      break;
    }

    if (this->config.use_escape && c == XMODEM_DLE) {
      escape = true;
      continue;
    }
    if (escape) {
      c = c ^ 0x40;
      escape = false;
    }

    packet_buffer[i++] = (uint8_t)c;
    checksum = this->calculate_checksum(checksum, c);
  }

  // Get packet footer (checksum)
  uint8_t footer_size = (this->config.use_crc ? 2 : 1);
  if (result) {
    for (i = 0; i < footer_size; i++) {
      c = stdio_getchar_timeout_us(read_timeout);
      if (c == PICO_ERROR_TIMEOUT) {
        result = false;
        break;
      }
      footer_buffer[i] = (uint8_t)c;
    }
  }

  // Bad block index
  if (result) {
    uint8_t expected_header0 = (uint8_t)(block + 1);
    uint8_t expected_header1 = (0xff ^ expected_header0);

    if ((header_buffer[0] != expected_header0 ||
         header_buffer[1] != expected_header1)) {
      result = false;
      logger->logf(LogLevel::Error,
                   "Header mismatch: expected %d %d, received %d %d.",
                   expected_header0, expected_header1, header_buffer[0],
                   header_buffer[1]);
    }
  }

  // Bad checksum
  if (result) {
    uint16_t footer_checksum;
    if (this->config.use_crc) {
      footer_checksum = (uint16_t(footer_buffer[0]) << 8) | footer_buffer[1];
    } else {
      footer_checksum = footer_buffer[0];
    }
    if (footer_checksum != checksum) {
      result = false;
      logger->logf(LogLevel::Error, "CRC mismatch: expected %d, received %d.",
                   checksum, footer_checksum);
    }
  }

  if (result) {
    logger->log(LogLevel::Info, "ACK");
    putchar(XMODEM_ACK);

    // Copy packet into data buffer
    // TODO: Support SUB
    memcpy(buffer + receivedSize, packet_buffer, xmodem_receive_blocksize);
  } else {
    logger->log(LogLevel::Info, "NAK");
    putchar(XMODEM_NAK);
  }

  // TODO: Return size of block without SUB
  return result;
}

void XMODEM::abort() { this->abort(8, 1000); };

void XMODEM::abort(uint8_t count, uint timeout) {
  for (uint8_t i = 0; i < count; i++) {
    putchar(XMODEM_CAN);
  }
  while (stdio_getchar_timeout_us(timeout) != PICO_ERROR_TIMEOUT) {
  }
}

uint16_t XMODEM::calculate_checksum(uint16_t checksum, uint8_t value) {
  return this->calculate_checksum(checksum, value, this->config.use_crc);
}

uint16_t XMODEM::calculate_checksum(uint16_t checksum, uint8_t value,
                                    bool use_crc) {
  if (use_crc) {
    checksum = checksum ^ (uint16_t)value << 8;
    for (uint8_t i = 0; i < 8; i++) {
      if (checksum & 0x8000) {
        checksum = checksum << 1 ^ 0x1021;
      } else {
        checksum = checksum << 1;
      }
    }
  } else {
    checksum += value;
    checksum &= 0xff;
  }
  return checksum;
}
