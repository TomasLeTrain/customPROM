/*****************************************************************************/
/*****************************************************************************/
/**
 *
 * XMODEM CRC Communication
 *
 * Simple implementation of read and write using XMODEM CRC.  This is tied
 * directly to the PROM code, so the receive function writes the data to the
 * PROM device as each packet is received.  The complete file is not kept
 * in memory.
 */
#ifndef INCLUDE_CONFIGURE_H
#define INCLUDE_CONFIGURE_H

// #include "Arduino.h"
#include "CmdStatus.h"
#include "Configure.h"
#include "xmodem.hpp"

class XModem {
public:
  XModem(PromDevice &pd, CmdStatus &cs, XMODEM &xmodem)
      : promDevice(pd), cmdStatus(cs), xmodem(xmodem) {}
  uint32_t TestReceiveFile(uint32_t address, uint32_t size);
  uint32_t ReceiveFile(uint32_t address);
  bool SendFile(uint32_t address, uint32_t fileSize);
  void Cancel();

private:
  PromDevice &promDevice;
  CmdStatus &cmdStatus;
  XMODEM &xmodem;
};

#endif // #define INCLUDE_CONFIGURE_H
