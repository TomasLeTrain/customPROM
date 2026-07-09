#ifndef INCLUDE_PROM_ADDRESS_DRIVER_H
#define INCLUDE_PROM_ADDRESS_DRIVER_H

#include "utils.h"
#include <cstdint>

class PromAddressDriver {
public:
  static void begin();
  static void setAddress(uint32_t address);

private:
  static void setShiftAddress(byte addr);
};

#endif // #define INCLUDE_PROM_ADDRESS_DRIVER_H
