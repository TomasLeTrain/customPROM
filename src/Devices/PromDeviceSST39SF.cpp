#include "Configure.hpp"
#include "Utils.hpp"
#if defined(PROM_IS_SST39SF)

#include "PromAddressDriver.hpp"
#include "pico/stdlib.h"

// IO lines for the EEPROM device control
static uint WE_PIN = 0;
static uint CE_PIN = 21;
static uint OE_PIN = 1;

// Set the status of the device control pins
static void enableChip() { gpio_put(CE_PIN, LOW); }
static void disableChip() { gpio_put(CE_PIN, HIGH); }
static void enableOutput() { gpio_put(OE_PIN, LOW); }
static void disableOutput() { gpio_put(OE_PIN, HIGH); }
static void enableWrite() { gpio_put(WE_PIN, LOW); }
static void disableWrite() { gpio_put(WE_PIN, HIGH); }

PromDeviceSST39SF::PromDeviceSST39SF(uint32_t size, uint32_t maxWriteTime,
                                     bool polling)
    : PromDevice(size, 0, maxWriteTime, polling), currentSector(0xffffffff) {}

void PromDeviceSST39SF::begin() {
  PromDevice::begin();

  // Define the data bus as input initially so that it does not put out a
  // signal that could collide with output on the data pins of the EEPROM.
  setDataBusMode(INPUT);

  // Define the EEPROM control pins as output, making sure they are all
  // in the disabled state.
  gpio_init(CE_PIN);
  gpio_set_dir(CE_PIN, OUTPUT);
  disableChip();

  gpio_init(OE_PIN);
  gpio_set_dir(OE_PIN, OUTPUT);
  disableOutput();

  gpio_init(WE_PIN);
  gpio_set_dir(WE_PIN, OUTPUT);
  disableWrite();

  // This chip uses the shift register hardware for addresses, so initialize
  // that.
  PromAddressDriver::begin();
}

// Erase all 4K byte sectors containing the specified address range.
ERET PromDeviceSST39SF::erase(uint32_t start, uint32_t end) {
  // use erase chip sequence if possible
  if (start == 0 && end == this->end()) {
    eraseChip();
    return RET_OK;
  }

  else {
    start >>= 12;
    end >>= 12;
    for (uint32_t sector = start; (sector <= end); sector++) {
      eraseSector(sector << 12);
    }

    return RET_OK;
  }
}

// can be made faster by avoiding toggling WE/OE/CE between byte reads
void PromDeviceSST39SF::readData(uint8_t data[], uint32_t len,
                                 uint32_t address) {
  uint32_t end_addr = std::min(address + len, getSize());

  disableWrite();
  setDataBusMode(INPUT);
  enableChip();
  enableOutput();

  size_t buffer_idx = 0;
  for (uint32_t addr = address; addr < end_addr; addr++) {
    setAddress(addr);
    gpio_put(LED_PIN, (addr) & 0x400);

    // TODO: might be able to reduce even further since max read time is 70ns
    sleep_ns_500();

    data[buffer_idx++] = readDataBus();
  }

  disableOutput();
  disableChip();
}

// more opmimized than default writeData if writing to whole chip, since erase
// can be performed in 10 msec only
bool PromDeviceSST39SF::writeData(uint8_t data[], uint32_t len,
                                  uint32_t address) {
  bool status = true;

  // erase all sectors that will get used
  erase(address, address + len - 1);

  // write bytes
  for (uint32_t ix = 0; (ix < len); ix++) {
    gpio_put(LED_PIN, (address + ix) & 0x400);
    if (burnByteNoErase(data[ix], address + ix) == false) {
      status = false;
      break;
    }
  }

  return status;
}

// BEGIN PRIVATE METHODS
//

// Use the PromAddressDriver to set an address in the two address shift
// registers.
void PromDeviceSST39SF::setAddress(uint32_t address) {
  PromAddressDriver::setAddress(address);
}

// Read a byte from a given address
byte PromDeviceSST39SF::readByte(uint32_t address) {
  byte data = 0;

  disableWrite();

  setAddress(address);
  setDataBusMode(INPUT);

  enableChip();
  enableOutput();

  sleep_us(1);

  data = readDataBus();

  disableOutput();
  disableChip();

  return data;
}

// Burn a byte to the chip and verify that it was written.
bool PromDeviceSST39SF::burnByte(byte value, uint32_t address) {
  // Erase a sector before writing any new data to it.  Note that multiple
  // burnByte calls to the same sector will only do an erase on the first call.
  // If multiple burn calls will be needed for the same address, it is up to the
  // caller to erase the sector before writing.
  if (uint32_t newSector = address & 0xfffff000; newSector != currentSector) {
    eraseSector(address);
    currentSector = newSector;
  }

  return burnByteNoErase(value, address);
}

// Burns a byte and does not attempt to erase sector if needed.
// useful when using whole chip erase instead of erasing sector by sector
bool PromDeviceSST39SF::burnByteNoErase(byte value, uint32_t address) {
  bool status = false;

  disableOutput();
  disableWrite();

  setDataBusMode(OUTPUT);
  enableChip();
  setByte(0xaa, 0x5555);
  setByte(0x55, 0x2aaa);
  setByte(0xa0, 0x5555);
  setByte(value, address);

  status = waitForWriteCycleEnd(value);

  disableChip();

  return status;
}

bool PromDeviceSST39SF::waitForWriteCycleEnd(byte lastValue) {
  if (mSupportsDataPoll) {
    // Verify programming complete by reading the last value back until it
    // matches the value written twice in a row.  The D7 bit will read the
    // inverse of last written data and the D6 bit will toggle on each read
    // while in programming mode.
    //
    // This loop code takes about 18uSec to execute.  The max readcount is set
    // to the device's maxReadTime (in uSecs) divided by ten rather than
    // eighteen to ensure that it runs at least as long as the chip's timeout
    // value, even if some code optimizations are made later. In actual
    // practice, the loop will terminate much earlier because it will detect the
    // end of the write well before the max time.
    byte b1 = 0, b2 = 0;
    setDataBusMode(INPUT);
    sleep_us(1);
    for (int readCount = 1; (readCount < (mMaxWriteTime * 100)); readCount++) {
      // read first byte
      enableChip();
      enableOutput();
      sleep_us(1);
      b1 = readDataBus();

      // disable and wait to read next byte
      disableOutput();
      disableChip();
      sleep_us(1);

      // read second byte
      enableChip();
      enableOutput();
      sleep_us(1);
      b2 = readDataBus();

      // disable to prepare for next byte
      disableOutput();
      disableChip();
      sleep_us(1);

      if ((b1 == b2) && (b1 == lastValue)) {
        return true;
      }
    }

    debugLastExpected = lastValue;
    debugLastReadback = b2;
    return false;
  } else {
    // No way to detect success.  Just wait the max write time.
    sleep_us(mMaxWriteTime * 1000L);
    return true;
  }
}

// Set an address and data value and toggle the write control.  This is used to
// write control sequences, like the sector erase.  This is not a complete byte
// write function because it does not set the chip enable or the mode of the
// data bus.
void PromDeviceSST39SF::setByte(byte value, uint32_t address) {
  setAddress(address);
  writeDataBus(value);

  sleep_us(1);
  enableWrite();
  sleep_us(1);
  disableWrite();
}

void PromDeviceSST39SF::eraseSector(uint32_t addr) {
  disableOutput();
  disableWrite();
  setDataBusMode(OUTPUT);
  enableChip();
  setByte(0xaa, 0x5555);
  setByte(0x55, 0x2aaa);
  setByte(0x80, 0x5555);
  setByte(0xaa, 0x5555);
  setByte(0x55, 0x2aaa);
  setByte(0x30, addr & 0xfffff000);
  sleep_ms(28);
  disableChip();
}

void PromDeviceSST39SF::eraseChip() {
  disableOutput();
  disableWrite();
  setDataBusMode(OUTPUT);
  enableChip();
  setByte(0xaa, 0x5555);
  setByte(0x55, 0x2aaa);
  setByte(0x80, 0x5555);
  setByte(0xaa, 0x5555);
  setByte(0x55, 0x2aaa);
  setByte(0x10, 0x5555);

  // 100 msec according to spec
  sleep_ms(115);

  disableChip();
}

#endif // #if defined(PROM_IS_SST39SF)
