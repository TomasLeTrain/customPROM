#pragma once

#include "PromDevice.hpp"
#include "xmodem.hpp"

// handles lifetime of prom and xmodem instances
class CustomProm {
public:
  CustomProm() {}

  void promInit(PromDevice *given_prom) { prom = given_prom; }
  void loggerInit(Logger *given_logger) { logger = given_logger; }
  void xmodemInit(XMODEM *given_xmodem) { xmodem = given_xmodem; }

  PromDevice *getProm() { return prom; }
  XMODEM *getXmodem() { return xmodem; }
  Logger *getLogger() { return logger; }

  void setProm(PromDevice *newProm) {
    if (prom)
      delete prom;
    prom = newProm;
  }

  ~CustomProm() {
    if (prom)
      delete prom;
    if (xmodem)
      delete xmodem;
  }

  uint8_t *getFileBuffer();

  // returns fileSize if range [address,address + fileSize] read by device
  // equals the file
  uint32_t verifyDevice(uint32_t address, uint32_t fileSize);

  // reads the range [address, address + fileSize] from device into file
  void readFileFromDevice(uint32_t address, uint32_t fileSize);

  // writes the range [address, address + fileSize] from file into device
  bool writeDeviceFromFile(uint32_t address, uint32_t fileSize);

  // returns number of bytes received. Operation succeeds if return = fileSize
  uint32_t ReceiveFile(uint32_t fileSize);
  // returns if the operation was successful
  bool SendFile(uint32_t fileSize);

private:
  PromDevice *prom;
  XMODEM *xmodem;
  Logger *logger;

  // verifies that file[file_offset, file_offset + len] = other_buffer[0, len]
  uint32_t verifyBlock(uint8_t file_offset, uint8_t *other_buffer, size_t len);
};
