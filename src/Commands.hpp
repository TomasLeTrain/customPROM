#pragma once

#include "CustomProm.hpp"
#include "PromDevice.hpp"
#include "Utils.hpp"
#include "xmodem.hpp"
#include <cstdint>

class Commands {
public:
  CustomProm *custom_prom;

  Commands(CustomProm *custom_prom) : custom_prom(custom_prom) {}

  Logger *getLogger() { return custom_prom->getLogger(); }
  PromDevice *getProm() { return custom_prom->getProm(); }

  void cmd_blank();
  void cmd_checksum();
  void cmd_dump();
  void cmd_erase();
  void cmd_fill();
  void cmd_info();
  void cmd_lock();
  void cmd_poke();
  void cmd_read();
  void cmd_unlock();
  void cmd_write();
  void cmd_zap();
  void cmd_scan();
  void cmd_go_addr();
  void cmd_test();
  void cmd_pattern_fill();
  void cmd_dump_log();

private:
  const char *readAndGetCursor();

  void promptRange(uint32_t *start, uint32_t *end,
                   uint32_t default_start = unspec,
                   uint32_t default_end = unspec, bool required = false);

  void promptRangeValue(uint32_t *start, uint32_t *end, uint32_t *value,
                        uint32_t default_start = unspec,
                        uint32_t default_end = unspec,
                        uint32_t default_value = unspec, bool required = false);

  void promptStartAndSize(uint32_t *start, uint32_t *size,
                          uint32_t default_start = unspec,
                          uint32_t default_size = unspec,
                          bool required = false);

  void promptAddr(uint32_t *addr, uint32_t default_addr = unspec,
                  bool required = false);

  /**
   * Compute a 16 bit checksum from PROM data
   *
   * Note that this always reads an even number of bytes from the
   * device and will read one byte beyond the specified end
   * address if an odd number of bytes is specified by start and
   * end.
   */
  word checksumBlock(uint32_t start, uint32_t end);

  /**
   * Read data from the device and dump it in hex and ascii.
   **/
  uint32_t dumpBlock(uint32_t start, uint32_t end);

  /**
   * Fill a block of PROM data with a single value.
   *
   * @param start - start address
   * @param end - end address
   * @param val - data byte to write to all addresses
   */
  void fillBlock(uint32_t start, uint32_t end, byte val);

  /**
   * Verify that a block of PROM contains the all FF erased value.
   *
   * @param start - start address
   * @param end - end address
   */
  void erasedBlockCheck(uint32_t start, uint32_t end);

  /**
   * Write a series of bytes from the command line to the PROM.
   *
   * @param cursor - pointer to command line text
   */
  void pokeBytes(const char *pCursor);

  /**
   * Write a 32 byte test pattern to the PROM device and verify it
   * by reading back.  The pattern includes a walking 1 and a
   * walking zero, which may help to detect pins that are tied
   * together or swapped.
   *
   * @param start - start address
   */
  void zapTest(uint32_t start);

  void printRetStatus(ERET status);

  /**
   * Runs through a range of addresses, reading a single address
   * multiple times.  Fails if all of the reads for an address do
   * not produce that same value.
   *
   * @param start - start address
   * @param end - end address
   */
  void scanBlock(uint32_t start, uint32_t end);

  void goToAddr(uint32_t addr);

  /**
   * Reads a single address in the PROM multiple times and fails
   * if all of the reads do not produce the same value.
   *
   * @param addr - address to test
   */
  void testAddr(uint32_t addr);

  /**
   * Fill a PROM with a test pattern
   *
   * Each 8-byte block contains two bytes of 256-byte block number
   * followed by six bytes of byte number.
   *   00000  00 00 02 03 04 05 06 07  00 00 0a 0b 0c 0d 0e 0f
   *   00010  00 00 12 13 14 15 16 17  00 00 1a 1b 1c 1d 1e 1f
   *   00020  00 00 22 23 24 25 26 27  00 00 2a 2b 2c 2d 2e 2f
   *   ...
   *   000f0  00 00 f2 f3 f4 f5 f6 f7  00 00 fa fb fc fd fe ff
   *   00100  00 01 02 03 04 05 06 07  00 01 0a 0b 0c 0d 0e 0f
   *   00010  00 01 12 13 14 15 16 17  00 01 1a 1b 1c 1d 1e 1f
   *   ...
   *   3fff0  03 ff f2 f3 f4 f5 f6 f7  03 ff fa fb fc fd fe ff
   */
  void patternFill();
};
