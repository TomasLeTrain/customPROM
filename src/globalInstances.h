#pragma once

#include "XModem.h"

// Global status
inline CmdStatus cmdStatus;

// TODO: allow switching devices at runtime
// Define a device for an SST39SF Flash with the following parameters:
//   128K byte device capacity
//   10us max write time
//   Data polling supported
inline PromDeviceSST39SF prom(128 * 1024L, 10, true); // SST39SF010

// Global XModem driver
inline XMODEM other_xmodem(XMode::Original);
inline XModem xmodem(prom, cmdStatus, other_xmodem);
