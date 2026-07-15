#ifndef INCLUDE_PROM_DEVICE_H
#define INCLUDE_PROM_DEVICE_H

// #include "Arduino.h"
#include "utils.h"
#include <algorithm>

/*****************************************************************************/
/*****************************************************************************/
/**
 * PromDevice class
 *
 * Provides the interface to read and write data from a parallel PROM using the
 * Arduino.
 *
 * Block writes are supported on compatible devices by specifying a blockSize
 * in the constructor.  Use zero for devices that only support byte writes.
 */

enum ERET { RET_OK, RET_FAIL, RET_NOT_SUPPORT };

class PromDevice {
public:
  PromDevice(uint32_t size, uint16_t blockSize, uint32_t maxWriteTime,
             bool polling);
  bool writeData(uint8_t data[], uint32_t len, uint32_t address);

  // default readData loops byte by byte - can be optimized per chip
  virtual void readData(uint8_t data[], uint32_t len, uint32_t address) {
    // TODO: abstract data sanitization to somewhere else?
    uint32_t end_addr = std::min(address + len, getSize());

    size_t buffer_idx = 0;
    for (uint32_t addr = address; addr < end_addr; addr++) {
      data[buffer_idx++] = readData(addr);
    }
  }

  byte readData(uint32_t address) { return readByte(address); }
  void resetDebugStats();
  void printDebugStats();
  uint32_t end() const { return mSize - 1; }
  uint32_t getSize() const { return mSize; }

  virtual void begin();
  virtual const char *getName() = 0;
  virtual ERET disableSoftwareWriteProtect() { return RET_NOT_SUPPORT; }
  virtual ERET enableSoftwareWriteProtect() { return RET_NOT_SUPPORT; }
  virtual ERET erase(uint32_t start, uint32_t end) { return RET_NOT_SUPPORT; }
  virtual bool is_readback_safe() { return true; }

  uint32_t debugBlockWrites;  // Number of block write operations
  uint32_t debugLastAddress;  // Last address with an issue
  uint8_t debugLastExpected;  // Last expected readback value
  uint8_t debugLastReadback;  // Last actual readback value
  uint32_t debugRxDuplicates; // XModem received packet duplicates
  uint32_t debugExtraChars;   // XModem received bytes beyond first packet
  uint8_t debugRxStarts;      // XModem start transfer requests
  uint8_t debugRxSyncErrors;  // XModem unexpected characters after packet

  virtual ~PromDevice() = default;

protected:
  uint32_t mSize;      // Size of the device, in bytes
  uint16_t mBlockSize; // Block size for page writes, zero if N/A
  uint32_t
      mMaxWriteTime; // Max time (in ms) to wait for write cycle to complete
  bool mSupportsDataPoll; // End of write detected by data polling

  void setDataBusMode(bool out);
  byte readDataBus();
  void writeDataBus(byte data);

  virtual void setAddress(uint32_t address) = 0;
  virtual byte readByte(uint32_t address) = 0;
  virtual bool burnByte(byte value, uint32_t address) = 0;
  virtual bool burnBlock(byte data[], uint32_t len, uint32_t address) {
    return false;
  }
};

#endif // #define INCLUDE_PROM_DEVICE_H
