#include "PromDevice.hpp"
#include "Configure.hpp"
#include <cstdio>
#include <hardware/gpio.h>

// data_map[bit] = pin
const int DATA_MAP[8] = {15, 14, 13, 20, 19, 18, 17, 16};

PromDevice::PromDevice(uint32_t size, uint16_t blockSize, uint32_t maxWriteTime,
                       bool polling)
    : mSize(size), mBlockSize(blockSize), mMaxWriteTime(maxWriteTime),
      mSupportsDataPoll(polling) {}

void PromDevice::begin() {
  // initialize data pins
  for (size_t i = 0; i < 8; i++) {
    gpio_init(DATA_MAP[i]);
  }
  setDataBusMode(INPUT);
}

// Write a block of data to the device.  If the device supports block writes,
// the data will be broken into chunks and written using the block mode.
// Otherwise, each byte will be individually written and verified.
bool PromDevice::writeData(uint8_t data[], uint32_t len, uint32_t address) {
  bool status = true;

  if (mBlockSize == 0) {
    // Device does not support block writes.
    for (uint32_t ix = 0; (ix < len); ix++) {
      if (burnByte(data[ix], address + ix) == false) {
        status = false;
        break;
      }
    }
  } else {
    uint32_t offset = 0;
    uint32_t chunkSize;
    if (address & (mBlockSize - 1)) {
      // Address does not start on a block boundary.  Adjust the size of
      // the first block to fit within a single block.
      chunkSize = mBlockSize - (address & (mBlockSize - 1));
      chunkSize = (chunkSize > len) ? len : chunkSize;
      if (burnBlock(data, chunkSize, address) == false) {
        return false;
      }
      offset += chunkSize;
      len -= chunkSize;
    }

    // All writes are now aligned to block boundaries, so write full blocks
    // or remaining length, whichever is smaller.
    while (len > 0) {
      chunkSize = (len > mBlockSize) ? mBlockSize : len;
      if (burnBlock(data + offset, chunkSize, address + offset) == false) {
        status = false;
        break;
      }
      offset += chunkSize;
      len -= chunkSize;
    }
  }

  return status;
}

void PromDevice::resetDebugStats() {
  debugBlockWrites = 0;
  debugLastAddress = 0;
  debugLastExpected = 0;
  debugLastReadback = 0;
  debugRxDuplicates = 0;
  debugExtraChars = 0;
  debugRxStarts = 0;
  debugRxSyncErrors = 0;
}
void PromDevice::printDebugStats() {
  printf("debugBlockWrites:  ");
  printf("%u\r\n", debugBlockWrites);
  printf("debugLastAddress:  ");
  printf("%#08X\r\n", debugLastAddress);
  printf("debugLastExpected: ");
  printf("%#08X\r\n", debugLastExpected);
  printf("debugLastReadback: ");
  printf("%#08X\r\n", debugLastReadback);
  printf("debugRxDuplicates: ");
  printf("%u\r\n", debugRxDuplicates);
  printf("debugExtraChars:   ");
  printf("%u\r\n", debugExtraChars);
  printf("debugRxStarts:     ");
  printf("%u\r\n", debugRxStarts);
  printf("debugRxSyncErrors: ");
  printf("%u\r\n", debugRxSyncErrors);
}

// BEGIN PRIVATE METHODS
//

// Set the I/O state of the data bus.
void PromDevice::setDataBusMode(bool out) {
  for (size_t i = 0; i < 8; i++) {
    gpio_set_dir(DATA_MAP[i], out);
  }
}

// Read a byte from the data bus.  The caller must set the bus to input_mode
// before calling this or no useful data will be returned.
byte PromDevice::readDataBus() {
  byte result = 0;
  for (size_t i = 0; i < 8; i++) {
    result |= gpio_get(DATA_MAP[i]) << i;
  }
  return result;
}

// Write a byte to the data bus.  The caller must set the bus to output_mode
// before calling this or no data will be written.
void PromDevice::writeDataBus(byte data) {
  for (size_t i = 0; i < 8; i++) {
    gpio_put(DATA_MAP[i], (data >> i) & 1u);
  }
}
