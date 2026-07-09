// This controls the shift register that generates the address lines for A0..A15
// for most chip families.  This is not used by the PromDevice8755A code.
//
// Note that this uses direct port control instead of digitalWrite calls so that
// the code can run fast enough to meet the tBLC requirements for SDP and block
// writes.  This sacrifices portability and readability for speed. //
//
// This code will only work on Arduino Uno and Nano hardware.  The ports for
// other Arduinos map to different IO pins.

#include "PromAddressDriver.h"
#include "pico/stdlib.h"
#include <cstddef>
#include <cstdint>
#include <pico/time.h>

// shift registers for addrs higher than 12
#define SHIFT_ADDR_CLK 0
#define SHIFT_ADDR_DATA 0

// addr_map[addr] = pin (for addr 0-12)
const int ADDR_MAP[13] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};

// Define masks for the address clk and data lines on PC3..PC5 for direct port
// control.
// #define ADDR_CLK_HI_MASK 0x08
// #define ADDR_CLK_LO_MASK 0x10
// #define ADDR_DATA_MASK 0x20

// For larger ROMs, address lines A16..A18 are controlled by D10..D12
// (PB2..PB4).
// #define UPPER_ADDR_MASK 0x1c

// When using the 74LS595 shift registers, the RCLK lines of both shift
// registers can be connected to D13 (PB5).  Uncomment the #define
// SHIFT_REGISTER_IS_595 in Configure.h to enable the code for this.
// #define RCLK_595_MASK 0x20

void PromAddressDriver::begin() {
  // The address control pins are always outputs.
  gpio_init(SHIFT_ADDR_CLK);
  gpio_set_dir(SHIFT_ADDR_CLK, OUTPUT);
  gpio_put(SHIFT_ADDR_CLK, LOW);

  gpio_init(SHIFT_ADDR_DATA);
  gpio_set_dir(SHIFT_ADDR_DATA, OUTPUT);
  gpio_put(SHIFT_ADDR_DATA, LOW);

  for (int i = 0; i < sizeof(ADDR_MAP) / sizeof(ADDR_MAP[0]); i++) {
    gpio_init(ADDR_MAP[i]);
    gpio_set_dir(ADDR_MAP[i], OUTPUT);
  }

  // To save time, the setAddress only writes the hi byte if it has changed.
  // The value used to detect the change is initialized to a non-zero value,
  // so set an initial address to avoid the the case where the first address
  // written is the 'magic' initial address.
  setAddress(0x0000);
}

// Set a 16 bit address in the two address shift registers and
// the upper bits on the extened address pins.
void PromAddressDriver::setAddress(uint32_t address) {
  size_t num_addr_pins = sizeof(ADDR_MAP) / sizeof(ADDR_MAP[0]);
  byte shift_addr = (address >> num_addr_pins) & 0xff;

  static byte lastShift = 0xff;

  if (shift_addr != lastShift) {
    setShiftAddress(shift_addr);
    lastShift = shift_addr;
  }
}

void PromAddressDriver::setShiftAddress(byte addr) {
  // Make sure the clock is low to start.
  gpio_put(SHIFT_ADDR_CLK, LOW);

  // Shift 8 bits in, starting with the MSB.
  for (int ix = 0; (ix < 8); ix++) {
    // Set the data bit
    gpio_put(SHIFT_ADDR_DATA, addr & 0x80);

    // Toggle the clock high then low
    gpio_put(SHIFT_ADDR_CLK, HIGH);
    sleep_us(3);
    gpio_put(SHIFT_ADDR_CLK, LOW);
    addr <<= 1;
  }

  // Toggle the RCLK pin to output the data for 74LS595 shift registers.  This
  // pin is not connected when using 74LS164 shift registers.
  // PORTB &= ~RCLK_595_MASK;
  // delayMicroseconds(1);
  // PORTB |= RCLK_595_MASK;
  // delayMicroseconds(1);
  // PORTB &= ~RCLK_595_MASK;
}
