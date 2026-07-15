#pragma once

#include "CmdStatus.h"
#include "PromDevice.h"
#include "xmodem.hpp"

// handles lifetime of prom and xmodem instances
class CustomProm {
public:
  CustomProm() {}

  void xmodemInit(XMODEM *given_xmodem) { xmodem = given_xmodem; }
  void promInit(PromDevice *given_prom) { prom = given_prom; }

  PromDevice *getProm() { return prom; }
  XMODEM *getXmodem() { return xmodem; }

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

private:
  PromDevice *prom;
  XMODEM *xmodem;

  uint8_t *getInputFileBuffer();
  uint8_t *getOutputFileBuffer();
  bool inputOutputBuffersEqual(size_t len);

  void readFileFromDevice(uint32_t address, uint32_t fileSize);
  bool writeDeviceFromFile(uint32_t address, uint32_t fileSize);
  uint32_t ReceiveFile(uint32_t fileSize);
  bool SendFile(uint32_t fileSize);
};
