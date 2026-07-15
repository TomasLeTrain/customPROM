#include "customProm.h"
#include "CmdStatus.h"
#include <algorithm>
#include <cstdio>
#include <pico/stdio.h>
#include <pico/time.h>

#include "xmodem.hpp"

// TODO: make more configurable
static const uint file_buffer_size = 131072 + 5;
static uint8_t input_file_buffer[file_buffer_size];
static uint8_t output_file_buffer[file_buffer_size];

uint8_t *CustomProm::getInputFileBuffer() { return input_file_buffer; }
uint8_t *CustomProm::getOutputFileBuffer() { return output_file_buffer; }

bool CustomProm::inputOutputBuffersEqual(size_t len) {
  for (size_t i = 0; i < len; i++) {
    if (input_file_buffer[i] != output_file_buffer[i])
      return false;
  }
  return true;
}

void CustomProm::readFileFromDevice(uint32_t address, uint32_t fileSize) {
  prom->readData(output_file_buffer, fileSize, address);
}

bool CustomProm::writeDeviceFromFile(uint32_t address, uint32_t fileSize) {
  // TODO: need to do error checking here?
  return prom->writeData(input_file_buffer, fileSize, address);
}

uint32_t CustomProm::ReceiveFile(uint32_t fileSize) {
  return xmodem->receive(input_file_buffer, fileSize);
}

bool CustomProm::SendFile(uint32_t fileSize) {
  return xmodem->send(output_file_buffer, fileSize);
}
