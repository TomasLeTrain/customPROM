#include "CustomProm.hpp"
#include <algorithm>
#include <cstdio>
#include <pico/stdio.h>
#include <pico/time.h>

#include "xmodem.hpp"

// TODO: make more configurable?
static const uint file_buffer_size = 131072 + 5;
static uint8_t file_buffer[file_buffer_size];

uint8_t *CustomProm::getFileBuffer() { return file_buffer; }

uint32_t CustomProm::verifyBlock(uint8_t file_offset, uint8_t *other_buffer,
                                 size_t len) {
  for (size_t i = 0; i < len; i++) {
    if (file_buffer[file_offset + i] != other_buffer[i])
      return i;
  }
  return len;
}

// FIXME: assumes address and file size divide evenly
uint32_t CustomProm::verifyDevice(uint32_t address, uint32_t fileSize) {
  const uint32_t block_size = 4096;
  uint8_t *block_buffer = new uint8_t[block_size];

  uint32_t end = std::min(address + fileSize, prom->getSize());

  for (uint32_t idx = 0; idx + address < end; idx += block_size) {
    prom->readData(block_buffer, block_size, idx + address);
    if (uint32_t equal_res = verifyBlock(idx, block_buffer, block_size);
        equal_res != block_size) {
      delete[] block_buffer;
      return equal_res + idx + address;
    }
  }

  delete[] block_buffer;
  return fileSize;
}

void CustomProm::readFileFromDevice(uint32_t address, uint32_t fileSize) {
  prom->readData(file_buffer, fileSize, address);
}

bool CustomProm::writeDeviceFromFile(uint32_t address, uint32_t fileSize) {
  // TODO: need to do error checking here?
  return prom->writeData(file_buffer, fileSize, address);
}

uint32_t CustomProm::ReceiveFile(uint32_t fileSize) {
  return xmodem->receive(file_buffer, fileSize);
}

bool CustomProm::SendFile(uint32_t fileSize) {
  return xmodem->send(file_buffer, fileSize);
}
