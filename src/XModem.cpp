#include "XModem.h"
#include "CmdStatus.h"
#include <cstdio>
#include <pico/stdio.h>
#include <pico/time.h>

#include "xmodem.hpp"

// TODO: make more configurable
static const uint generic_buffer_size = 131072 + 5;
static uint8_t generic_buffer[generic_buffer_size];

uint32_t XModem::TestReceiveFile(uint32_t address, uint32_t fileSize) {
  printf("Send the image file using XMODEM\r\n");
  return xmodem.receive(generic_buffer, fileSize);
}

uint32_t XModem::ReceiveFile(uint32_t address, uint32_t fileSize) {
  printf("Send the image file using XMODEM\r\n");
  auto result = xmodem.receive(generic_buffer, fileSize);
}

bool XModem::SendFile(uint32_t address, uint32_t fileSize) {
  printf("Send the image file using XMODEM\r\n");
  auto result = xmodem.send(generic_buffer, fileSize);
}
