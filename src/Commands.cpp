#include "Commands.hpp"
#include <cstring>

/**
 * Compute a 16 bit checksum from PROM data
 *
 * Note that this always reads an even number of bytes from the
 * device and will read one byte beyond the specified end
 * address if an odd number of bytes is specified by start and
 * end.
 */
word Commands::checksumBlock(uint32_t start, uint32_t end) {
  word checksum = 0;

  for (uint32_t addr = start; (addr <= end); addr += 2) {
    word w = getProm()->readData(addr);
    w <<= 8;
    w |= getProm()->readData(addr + 1);
    checksum += w;
  }

  return checksum;
}

/**
 * Read data from the device and dump it in hex and ascii.
 **/
uint32_t Commands::dumpBlock(uint32_t start, uint32_t end) {
  char line[81];
  //  01234567891 234567892 234567893 234567894 234567895 234567896 234567897
  //  23456789 01234: 01 23 45 67  89 ab cf ef  01 23 45 67  89 ab cd
  //  ef  1.2.3.4. 5.6.7.8.
  int count = 0;

  memset(line, ' ', sizeof(line));

  char *pHex = line;
  char *pChar = line + 59;
  for (uint32_t addr = start; (addr <= end); addr++) {
    if (count == 0) {
      // print out the address at the beginning of the line
      pHex = line;
      pChar = line + 59;
      *pHex++ = hexMap[(addr >> 16) & 0x0f];
      *pHex++ = hexMap[(addr >> 12) & 0x0f];
      *pHex++ = hexMap[(addr >> 8) & 0x0f];
      *pHex++ = hexMap[(addr >> 4) & 0x0f];
      *pHex++ = hexMap[(addr) & 0x0f];
      *pHex++ = ':';
      *pHex++ = ' ';
    }

    byte data = getProm()->readData(addr);
    *pHex++ = hexMap[data >> 4];
    *pHex++ = hexMap[data & 0x0f];
    *pHex++ = ' ';
    *pChar++ = ((data < 32) | (data >= 127)) ? '.' : data;

    if ((count & 3) == 3) {
      *pHex++ = ' ';
    }
    if ((count & 7) == 7) {
      *pChar++ = ' ';
    }
    if ((++count >= 16) || (addr == end)) {
      *pChar = '\0';
      printf("%s\r\n", line);
      if (checkForBreak()) {
        return addr;
      }
      memset(line, ' ', sizeof(line));
      count = 0;
    }
  }

  if (count) {
    printf("\r\n");
  }

  return end + 1;
}

/**
 * Fill a block of PROM data with a single value.
 *
 * @param start - start address
 * @param end - end address
 * @param val - data byte to write to all addresses
 */
void Commands::fillBlock(uint32_t start, uint32_t end, byte val) {
  enum { BLOCK_SIZE = 32 };
  byte block[BLOCK_SIZE];

  for (int ix = 0; ix < BLOCK_SIZE; ix++) {
    block[ix] = val;
  }

  for (uint32_t addr = start; (addr <= end); addr += BLOCK_SIZE) {
    uint32_t writeLen = ((end - addr + 1) < BLOCK_SIZE) ? (end - addr + 1)
                                                        : uint32_t(BLOCK_SIZE);
    if (!getProm()->writeData(block, writeLen, addr)) {
      getLogger()->log(LogLevel::Error, "Write failed");
      printf("Write failed\r\n");
      return;
    }
  }
}

/**
 * Verify that a block of PROM contains the all FF erased value.
 *
 * @param start - start address
 * @param end - end address
 */
void Commands::erasedBlockCheck(uint32_t start, uint32_t end) {
  for (uint32_t addr = start; (addr <= end); addr++) {
    byte val = getProm()->readData(addr);
    if (val != 0xff) {
      getLogger()->logf(LogLevel::Error,
                        "Block is not erased addr=0x%05x value=0x%02x", addr,
                        val);
      printf("Block is not erased addr=0x%05x value=0x%02x\r\n", addr, val);
      return;
    }
  }
  getLogger()->log(LogLevel::Debug, "Block is erased");
  printf("Block is erased\r\n");
}

/**
 * Write a series of bytes from the command line to the getProm()->
 *
 * @param cursor - pointer to command line text
 */
void Commands::pokeBytes(const char *pCursor) {
  uint32_t val;
  uint32_t start;
  unsigned byteCtr = 0;

  enum { BLOCK_SIZE = 32 };
  byte data[BLOCK_SIZE];

  // first value returned is the starting address
  start = getHex32(pCursor, 0);

  while (((val = getHex32(pCursor)) != unspec) && (byteCtr < BLOCK_SIZE)) {
    data[byteCtr++] = byte(val);
  }

  if (byteCtr > 0) {
    if (!getProm()->writeData(data, byteCtr, start)) {
      getLogger()->log(LogLevel::Error, "Write failed");
      printf("Write failed\r\n");
      return;
    }
  } else {
    getLogger()->log(LogLevel::Error, "Missing address or data");
    printf("Missing address or data\r\n");
    return;
  }

  sleep_ms(100);

  if (!getProm()->is_readback_safe()) {
    // This chip uses the CE line for write control, so don't do the read
    // because it could cause a write operation that would corrupt the data.
    // cmdStatus->info("Poke complete");
    getLogger()->log(LogLevel::Info, "Poke complete");
    printf("Missing address or data\r\n");
    return;
  }

  for (unsigned ix = 0; ix < byteCtr; ix++) {
    byte val = getProm()->readData(start + ix);
    if (val != data[ix]) {
      // cmdStatus->error("Verify failed");
      // cmdStatus->setValueHex(0, "addr", start + ix);
      // cmdStatus->setValueHex(1, "read", val);
      // cmdStatus->setValueHex(2, "expected", data[ix]);
      return;
    }
  }
  // cmdStatus->info("Poke successful");
}

/**
 * Write a 32 byte test pattern to the PROM device and verify it
 * by reading back.  The pattern includes a walking 1 and a
 * walking zero, which may help to detect pins that are tied
 * together or swapped.
 *
 * @param start - start address
 */
void Commands::zapTest(uint32_t start) {
  byte testData[] = {'A',  'B',  'C',  'D',  'E',  'F',  'G',  'H',
                     0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80,
                     0x7f, 0xbf, 0xdf, 0xef, 0xf7, 0xfb, 0xfd, 0xfe,
                     0x00, 0xff, 0x55, 0xaa, '0',  '1',  '2',  '3'};

  if (!getProm()->writeData(testData, sizeof(testData), start)) {
    getLogger()->log(LogLevel::Error, "Write failed");
    return;
  }

  sleep_ms(100);

  if (!getProm()->is_readback_safe()) {
    // This chip uses the CE line for write control, so don't do the read
    // because it could cause a write operation that would corrupt the data.
    printf("Write test complete\r\n");
    return;
  }

  for (uint ix = 0; ix < sizeof(testData); ix++) {
    byte val = getProm()->readData(start + ix);
    if (val != testData[ix]) {
      getLogger()->logf(LogLevel::Error,
                        "Verify failed addr=0x%05x read=0x%05x expected=0x%05x",
                        start + ix, val, testData[ix]);
      return;
    }
  }
  printf("Write test successful\r\n");
}

void Commands::printRetStatus(ERET status) {
  switch (status) {
  case RET_OK:
    printf("OK\r\n");
    break;
  case RET_FAIL:
    printf("FAILED\r\n");
    break;
  case RET_NOT_SUPPORT:
    printf("NOT SUPPORTED\r\n");
    break;
  }
}

/**
 * Runs through a range of addresses, reading a single address
 * multiple times.  Fails if all of the reads for an address do
 * not produce that same value.
 *
 * @param start - start address
 * @param end - end address
 */
void Commands::scanBlock(uint32_t start, uint32_t end) {
  bool failed = false;

  enum { SCAN_TESTS = 10 };

  for (uint32_t addr = start; (addr <= end); addr++) {
    byte values[SCAN_TESTS];
    values[0] = getProm()->readData(addr);
    bool fail = false;
    for (int ix = 1; (ix < SCAN_TESTS); ix++) {
      values[ix] = getProm()->readData(addr);
      if (values[ix] != values[0]) {
        fail = true;
      }
    }
    if (fail) {
      printHex32(addr);
      printf(": ");
      for (int ix = 0; (ix < SCAN_TESTS); ix++) {
        printByte(values[ix]);
        printf(" ");
      }
      printf("\r\n");
      getLogger()->logf(LogLevel::Error,
                        "Repeated reads returned different values addr=0x%05x",
                        addr);
      printf("Repeated reads returned different values addr=0x%05x\r\n", addr);
      break;
    }

    if (addr == 0xffff)
      break;
  }
}

void Commands::goToAddr(uint32_t addr) {
  byte result = getProm()->readData(addr);
  printf("read: addr=0x%05x data=0x%02x\r\n", addr, result);
}

/**
 * Reads a single address in the PROM multiple times and fails
 * if all of the reads do not produce the same value.
 *
 * @param addr - address to test
 */
void Commands::testAddr(uint32_t addr) {
  getLogger()->clear_log();
  enum { NUM_TESTS = 100 };

  bool fail = false;
  byte value;
  byte firstValue = getProm()->readData(addr);
  for (int ix = 1; (ix < NUM_TESTS); ix++) {
    value = getProm()->readData(addr);
    if (value != firstValue) {
      fail = true;
    }
  }
  if (fail) {
    getLogger()->logf(LogLevel::Error,
                      "Repeated reads returned different values addr=0x%05x "
                      "first read=0x%02x last read=0x%02x",
                      addr, firstValue, value);
  } else {
    getLogger()->log(LogLevel::Info, "Read test passed");
  }
  getLogger()->dump_log();
}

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
void Commands::patternFill() {
  enum { BLOCK_SIZE = 32 };
  byte block[BLOCK_SIZE];

  printf("Filling with pattern from 0 to ");
  printHex32(getProm()->end());
  printf("...");

  for (uint32_t addr = 0; (addr <= getProm()->end()); addr += BLOCK_SIZE) {
    for (unsigned ix = 0; (ix < BLOCK_SIZE); ix += 2) {
      if ((ix & 7) == 0) {
        block[ix] = (addr >> 16) & 0xff;
        block[ix + 1] = (addr >> 8) & 0xff;
      } else {
        block[ix] = (addr + ix) & 0xff;
        block[ix + 1] = (addr + ix + 1) & 0xff;
      }
    }

    if (!getProm()->writeData(block, BLOCK_SIZE, addr)) {
      // cmdStatus->error("Write failed");
      return;
    }
  }
}

const char *Commands::readAndGetCursor() {
  stdio_flush();
  return readLine();
}

void Commands::promptRange(uint32_t *start, uint32_t *end,
                           uint32_t default_start, uint32_t default_end,
                           bool required) {
  if (required) {
    printf("\r\nEnter range [start end] in hex: ");
  } else {
    printf("\r\nEnter range [start end] in hex (none for full device range): ");
  }

  const char *pCursor = readAndGetCursor();
  *start = getHex32(pCursor, default_start);
  *end = getHex32(pCursor, default_end);
}

void Commands::promptRangeValue(uint32_t *start, uint32_t *end, uint32_t *value,
                                uint32_t default_start, uint32_t default_end,
                                uint32_t default_value, bool required) {
  if (required) {
    printf("\r\nEnter [start end value] in hex: ");
  } else {
    printf("\r\nEnter range [start end] in hex (none for whole device): ");
  }

  const char *pCursor = readAndGetCursor();
  *start = getHex32(pCursor, default_start);
  *end = getHex32(pCursor, default_end);
  *value = getHex32(pCursor, default_end);
}

void Commands::promptStartAndSize(uint32_t *start, uint32_t *size,
                                  uint32_t default_start, uint32_t default_size,
                                  bool required) {
  if (required) {
    printf("\r\nEnter [start size] in hex: ");
  } else {
    printf("\r\nEnter [start size] in hex (none for whole device):  ");
  }

  const char *pCursor = readAndGetCursor();
  *start = getHex32(pCursor, default_start);
  *size = getHex32(pCursor, default_size);
}

void Commands::promptAddr(uint32_t *addr, uint32_t default_addr,
                          bool required) {
  if (required) {
    printf("\r\nEnter addr in hex: ");
  } else {
    printf("\r\nEnter addr in hex (none for 0):  ");
  }

  const char *pCursor = readAndGetCursor();
  *addr = getHex32(pCursor, default_addr);
}

void Commands::cmd_blank() {
  getLogger()->log(LogLevel::Debug, "Command blank...");
  uint32_t start, end;
  promptRange(&start, &end, 0, getProm()->end());

  erasedBlockCheck(start, end);
}

void Commands::cmd_checksum() {
  getLogger()->log(LogLevel::Debug, "Command checksum...");
  uint32_t start, end;
  promptRange(&start, &end, 0, getProm()->end());

  word w = checksumBlock(start, end);
  printf("Checksum ");
  printWord(start);
  printf("-");
  printWord(end);
  printf(" = ");
  printWord(w);
  printf("\r\n");
}

void Commands::cmd_dump() {
  getLogger()->log(LogLevel::Debug, "Command dump...");
  static uint32_t dump_next = 0;

  uint32_t start, end;
  promptRange(&start, &end, dump_next, unspec);

  // must handle end after start in case start changed
  end = if_unspec(end, start + 0xff);

  dump_next = dumpBlock(start, end);
}

void Commands::cmd_erase() {
  getLogger()->log(LogLevel::Debug, "Command erase...");
  uint32_t start, end;
  promptRange(&start, &end, unspec, unspec, true);

  if (start == unspec || end == unspec) {
    printf("Erase requires explicit start, end\r\n");
  } else {
    printRetStatus(getProm()->erase(start, end));
  }
}

void Commands::cmd_fill() {
  getLogger()->log(LogLevel::Debug, "Command fill...");
  uint32_t start, end, val;
  promptRangeValue(&start, &end, &val, unspec, unspec, unspec, true);

  if (start == unspec || end == unspec || val == unspec) {
    printf("Fill requires explicit start, end and value\r\n");
  } else {
    getProm()->resetDebugStats();
    fillBlock(start, end, (byte)val);
  }
}

void Commands::cmd_info() { getProm()->printDebugStats(); }

void Commands::cmd_lock() {
  printf("Writing the lock code to enable Software Write Protect mode: ");
  printRetStatus(getProm()->enableSoftwareWriteProtect());
}

void Commands::cmd_poke() {
  getLogger()->log(LogLevel::Debug, "Command poke...");
  getProm()->resetDebugStats();
  printf("Enter address then data in the format [sssss dd dd...]: ");
  pokeBytes(readAndGetCursor());
}

void Commands::cmd_read() {
  getLogger()->log(LogLevel::Debug, "Command read...");
  uint32_t start, end, numBytes;
  promptRange(&start, &end, 0, getProm()->end());

  uint32_t size = end - start + 1;

  // read back data from device
  custom_prom->readFileFromDevice(start, size);
  bool send_success = custom_prom->SendFile(size);
  if (!send_success) {
    // TODO: handle error
  }
  // cmdStatus->info("Send complete.");
  // cmdStatus->setValueDec(0, "NumBytes", end - start + 1);
}

void Commands::cmd_unlock() {
  printf("Writing the unlock code to disable Software Write Protect mode: ");
  printRetStatus(getProm()->disableSoftwareWriteProtect());
}

void Commands::cmd_write() {
  getLogger()->log(LogLevel::Debug, "Command write...");
  uint32_t start, size, numBytes;
  promptStartAndSize(&start, &size, 0, getProm()->getSize(), true);

  getProm()->resetDebugStats();

  // receive file through xmodem
  uint32_t received_size = custom_prom->ReceiveFile(size);
  if (received_size != size) {
    // TODO: handle error
  }
  // write to device
  bool write_sucessful = custom_prom->writeDeviceFromFile(start, size);
  if (!write_sucessful) {
    // TODO: handle error
  }
  // read back data from device
  // custom_getProm()->readFileFromDevice(start, size);

  // compare written data to data read from device
  bool verify_success = custom_prom->verifyDevice(start, size);

  if (!verify_success) {
    // TODO: handle error
    // TODO: give detailed error on where it failed
  }

  // if (numBytes) {
  //   // cmdStatus->info("Success writing to EEPROM device.");
  //   // cmdStatus->setValueDec(0, "NumBytes", numBytes);
  // } else {
  //   // cmdStatus->info("Success writing to EEPROM device.");
  //   // cmdStatus->setValueDec(0, "NumBytes", numBytes);
  // }
}

void Commands::cmd_zap() {
  getLogger()->log(LogLevel::Debug, "Command zap...");
  uint32_t addr;
  promptAddr(&addr, 0);

  getProm()->resetDebugStats();
  zapTest(addr);
}

void Commands::cmd_scan() {
  getLogger()->log(LogLevel::Debug, "Command scan...");
  uint32_t start, end;
  promptRange(&start, &end, 0, getProm()->end());
  scanBlock(start, end);
}

void Commands::cmd_go_addr() {
  getLogger()->log(LogLevel::Debug, "Command go addr...");
  uint32_t addr;
  promptAddr(&addr, 0);
  goToAddr(addr);
}

void Commands::cmd_test() {
  getLogger()->log(LogLevel::Debug, "Command test...");
  uint32_t addr;
  promptAddr(&addr, 0);
  testAddr(addr);
}
void Commands::cmd_pattern_fill() {
  getLogger()->log(LogLevel::Debug, "Pattern fill...");
  patternFill();
}
void Commands::cmd_dump_log() {
  printf("Logs:\r\n\r\n");
  getLogger()->dump_log();
}
