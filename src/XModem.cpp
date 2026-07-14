#pragma once

#include "XModem.h"
#include "CmdStatus.h"
// #include "custom_stdio.hpp"
#include <cstdio>
#include <pico/stdio.h>
#include <pico/time.h>

#include "xmodem.hpp"

static const uint generic_buffer_size = 131072 + 5;
static uint8_t generic_buffer[generic_buffer_size];

uint32_t XModem::TestReceiveFile(uint32_t address, uint32_t size) {
  printf("Send the image file using XMODEM\r\n");
  return xmodem.receive(generic_buffer, size);
}

uint32_t XModem::ReceiveFile(uint32_t address) { return 0; }

bool XModem::SendFile(uint32_t address, uint32_t fileSize) { return 0; }

void XModem::Cancel() { return; }
