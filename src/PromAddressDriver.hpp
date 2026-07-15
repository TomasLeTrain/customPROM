#ifndef INCLUDE_PROM_ADDRESS_DRIVER_H
#define INCLUDE_PROM_ADDRESS_DRIVER_H

#include "Utils.hpp"
#include <cstdint>

class PromAddressDriver {
public:
  static void begin();
  static void setAddress(uint32_t address);

private:
  static void setShiftAddress(uint8_t addr);
};

#endif // #define INCLUDE_PROM_ADDRESS_DRIVER_H
