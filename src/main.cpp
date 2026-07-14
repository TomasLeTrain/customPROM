/**
 * Read and write parallel EEPROMS with an interctive command-line interface.
 * Modules are available for ATMEL 28C series EEPROMs and Intel 8755A EPROMS.
 * Many other parallel EPROM/EEPROMs can be read, but not written, using the
 * 28C code.
 *
 * The 28C module supports block writes for better performance and
 * Software Data Protection (SDP) unlocking.
 *
 * ROM images are moved to and from a host computer using XMODEM.  This is
 * available in a number of terminal programs, such as TeraTerm and Minicom.
 *
 * The default hardware uses two 74LS164 shift registers as the low and
 * high address registers.
 **/

#include "CmdStatus.h"
#include "Configure.h"
#include "XModem.h"
#include "class/cdc/cdc_device.h"
#include "xmodem.hpp"
// #include "custom_stdio.hpp"
#include "command.hpp"
#include <cctype>
#include <cstdio>
#include <cstring>
#include <hardware/gpio.h>
#include <pico/binary_info.h>
#include <pico/stdio.h>
#include <pico/stdio_usb.h>
#include <pico/time.h>

static const char *MY_VERSION = "3.7";

// Global status
CmdStatus cmdStatus;

// TODO: allow switching devices at runtime
// Define a device for an SST39SF Flash with the following parameters:
//   128K byte device capacity
//   10us max write time
//   Data polling supported
PromDeviceSST39SF prom(128 * 1024L, 10, true); // SST39SF010

// Global XModem driver
static XMODEM other_xmodem(XMode::Original);
static XModem xmodem(prom, cmdStatus, other_xmodem);

/*****************************************************************************/
/*****************************************************************************/

/**
 * CLI parse functions
 */
const char hex[] = "0123456789abcdef";
const uint32_t unspec = ~0;
inline uint32_t if_unspec(uint32_t val, uint32_t repl) {
  return val == unspec ? repl : val;
}

enum {
  // CLI Commands
  CMD_INVALID,
  CMD_BLANK,
  CMD_CHECKSUM,
  CMD_DUMP,
  CMD_ERASE,
  CMD_FILL,
  CMD_INFO,
  CMD_LOCK,
  CMD_POKE,
  CMD_READ,
  CMD_UNLOCK,
  CMD_WRITE,
  CMD_ZAP,

  CMD_GO_ADDR,
  CMD_SCAN,
  CMD_TEST,
  CMD_PATTERN_FILL,
  CMD_LAST_STATUS
};

// Read a line of data from the serial connection.
// char *readLine(char *buffer, int len) {
//   for (int ix = 0; (ix < len); ix++) {
//     buffer[ix] = 0;
//   }
//
//   // read serial data until linebreak or buffer is full
//   char c = ' ';
//   int ix = 0;
//   do {
//     if (int read_char = stdio_getchar_timeout_us(100);
//         read_char != PICO_ERROR_TIMEOUT) {
//       c = read_char;
//       if ((c == '\b') && (ix > 0)) {
//         // Backspace, forget last character
//         --ix;
//       }
//       buffer[ix++] = c;
//       putchar(c);
//     }
//   } while ((c != '\n') && (c != '\r') && (ix < len));
//
//   buffer[ix - 1] = 0;
//   return buffer;
// }

byte parseCommand(char c) {
  byte cmd = CMD_INVALID;

  // Convert the command to lowercase.
  if ((c >= 'A') && (c <= 'Z')) {
    c |= 0x20;
  }

  switch (c) {
  case 'b':
    cmd = CMD_BLANK;
    break;
  case 'c':
    cmd = CMD_CHECKSUM;
    break;
  case 'd':
    cmd = CMD_DUMP;
    break;
  case 'e':
    cmd = CMD_ERASE;
    break;
  case 'f':
    cmd = CMD_FILL;
    break;
  case 'i':
    cmd = CMD_INFO;
    break;
  case 'l':
    cmd = CMD_LOCK;
    break;
  case 'p':
    cmd = CMD_POKE;
    break;
  case 'r':
    cmd = CMD_READ;
    break;
  case 'u':
    cmd = CMD_UNLOCK;
    break;
  case 'w':
    cmd = CMD_WRITE;
    break;
  case 'z':
    cmd = CMD_ZAP;
    break;

  case 's':
    cmd = CMD_SCAN;
    break;
  case 'g':
    cmd = CMD_GO_ADDR;
    break;
  case 't':
    cmd = CMD_TEST;
    break;
  case '!':
    cmd = CMD_PATTERN_FILL;
    break;
  case '/':
    cmd = CMD_LAST_STATUS;
    break;
  default:
    cmd = CMD_INVALID;
    break;
  }

  return cmd;
}

/************************************************************
 * convert a single hex character [0-9a-fA-F] to its value
 * @param char c single character (digit)
 * @return byte value of the digit (0-15)
 ************************************************************/
byte hexDigit(char c) {
  if ((c >= '0') && (c <= '9')) {
    return c - '0';
  } else if ((c >= 'a') && (c <= 'f')) {
    return c - 'a' + 10;
  } else if ((c >= 'A') && (c <= 'F')) {
    return c - 'A' + 10;
  } else {
    return 0xff;
  }
}

/************************************************************
 * Convert a hex string to a uint32_t value.
 * Skips leading spaces and terminates on the first non-hex
 * character.  Leading zeroes are not required.
 *
 * No error checking is performed - if no hex is found then
 * defaultValue is returned.  Similarly, a hex string of more than
 * 8 digits will return the value of the last 8 digits.
 * @param pointer to string with the hex value of the word (modified)
 * @return unsigned int represented by the digits
 ************************************************************/
uint32_t getHex32(char *&pData, uint32_t defaultValue = unspec) {
  uint32_t u32 = 0;

  while (isspace(*pData)) {
    ++pData;
  }

  if (isxdigit(*pData)) {
    while (isxdigit(*pData)) {
      u32 = (u32 << 4) | hexDigit(*pData++);
    }
  } else {
    u32 = defaultValue;
  }

  return u32;
}

void printByte(byte b) {
  char line[3];

  line[0] = hex[b >> 4];
  line[1] = hex[b & 0x0f];
  line[2] = '\0';

  printf("%s", line);
}

void printWord(word w) {
  char line[5];

  line[0] = hex[(w >> 12) & 0x0f];
  line[1] = hex[(w >> 8) & 0x0f];
  line[2] = hex[(w >> 4) & 0x0f];
  line[3] = hex[(w) & 0x0f];
  line[4] = '\0';

  printf("%s", line);
}

/*
 * Prints a 32 bit value as a hex.
 *
 * Note that no values over 5 digits are used in
 * this appication, so only 5 digits are printed.*/
void printHex32(uint32_t u32) {
  char line[6];

  line[0] = hex[(u32 >> 16) & 0x0f];
  line[1] = hex[(u32 >> 12) & 0x0f];
  line[2] = hex[(u32 >> 8) & 0x0f];
  line[3] = hex[(u32 >> 4) & 0x0f];
  line[4] = hex[(u32) & 0x0f];
  line[5] = '\0';

  printf("%s", line);
}

// If the user presses a key then pause until they press another.  Return true
// if Ctrl-C is pressed.
bool checkForBreak() {
  int c = stdio_getchar_timeout_us(100);
  if (c == PICO_ERROR_TIMEOUT)
    return false;
  else {
    while (c != PICO_ERROR_TIMEOUT) {
      if (c == 0x03)
        return true;
      c = stdio_getchar_timeout_us(100);
    }
  }

  return false;
}

/*****************************************************************************/
/*****************************************************************************/
/**
 * Command implementations
 */

/**
 * Compute a 16 bit checksum from PROM data
 *
 * Note that this always reads an even number of bytes from the
 * device and will read one byte beyond the specified end
 * address if an odd number of bytes is specified by start and
 * end.
 */
word checksumBlock(uint32_t start, uint32_t end) {
  word checksum = 0;
#if 1
  for (uint32_t addr = start; (addr <= end); addr += 2) {
    word w = prom.readData(addr);
    w <<= 8;
    w |= prom.readData(addr + 1);
    checksum += w;
  }
#else
  uint16_t crc = 0xffff;
  for (uint32_t addr = start; (addr <= end); addr++) {
    crc = crc ^ (uint16_t(prom.readData(addr)) << 8);
    for (int ix = 0; (ix < 8); ix++) {
      if (crc & 0x8000) {
        crc = (crc << 1) ^ 0x1021;
      } else {
        crc <<= 1;
      }
    }
  }
  checksum = crc;
#endif

  return checksum;
}

/**
 * Read data from the device and dump it in hex and ascii.
 **/
uint32_t dumpBlock(uint32_t start, uint32_t end) {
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
      *pHex++ = hex[(addr >> 16) & 0x0f];
      *pHex++ = hex[(addr >> 12) & 0x0f];
      *pHex++ = hex[(addr >> 8) & 0x0f];
      *pHex++ = hex[(addr >> 4) & 0x0f];
      *pHex++ = hex[(addr) & 0x0f];
      *pHex++ = ':';
      *pHex++ = ' ';
    }

    byte data = prom.readData(addr);
    *pHex++ = hex[data >> 4];
    *pHex++ = hex[data & 0x0f];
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
void fillBlock(uint32_t start, uint32_t end, byte val) {
  enum { BLOCK_SIZE = 32 };
  byte block[BLOCK_SIZE];

  for (int ix = 0; ix < BLOCK_SIZE; ix++) {
    block[ix] = val;
  }

  for (uint32_t addr = start; (addr <= end); addr += BLOCK_SIZE) {
    uint32_t writeLen = ((end - addr + 1) < BLOCK_SIZE) ? (end - addr + 1)
                                                        : uint32_t(BLOCK_SIZE);
    if (!prom.writeData(block, writeLen, addr)) {
      cmdStatus.error("Write failed");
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
void erasedBlockCheck(uint32_t start, uint32_t end) {
  for (uint32_t addr = start; (addr <= end); addr++) {
    byte val = prom.readData(addr);
    if (val != 0xff) {
      cmdStatus.error("Block is not erased");
      cmdStatus.setValueHex(0, "addr", addr);
      cmdStatus.setValueHex(1, "value", val);
      return;
    }
  }
  cmdStatus.info("Block is erased");
}

/**
 * Write a series of bytes from the command line to the PROM.
 *
 * @param cursor - pointer to command line text
 */
void pokeBytes(char *pCursor) {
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
    if (!prom.writeData(data, byteCtr, start)) {
      cmdStatus.error("Write failed");
      return;
    }
  } else {
    cmdStatus.error("Missing address or data");
    return;
  }

  sleep_ms(100);

  if (!prom.is_readback_safe()) {
    // This chip uses the CE line for write control, so don't do the read
    // because it could cause a write operation that would corrupt the data.
    cmdStatus.info("Poke complete");
    return;
  }

  for (unsigned ix = 0; ix < byteCtr; ix++) {
    byte val = prom.readData(start + ix);
    if (val != data[ix]) {
      cmdStatus.error("Verify failed");
      cmdStatus.setValueHex(0, "addr", start + ix);
      cmdStatus.setValueHex(1, "read", val);
      cmdStatus.setValueHex(2, "expected", data[ix]);
      return;
    }
  }
  cmdStatus.info("Poke successful");
}

/**
 * Write a 32 byte test pattern to the PROM device and verify it
 * by reading back.  The pattern includes a walking 1 and a
 * walking zero, which may help to detect pins that are tied
 * together or swapped.
 *
 * @param start - start address
 */
void zapTest(uint32_t start) {
  byte testData[] = {'A',  'B',  'C',  'D',  'E',  'F',  'G',  'H',
                     0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80,
                     0x7f, 0xbf, 0xdf, 0xef, 0xf7, 0xfb, 0xfd, 0xfe,
                     0x00, 0xff, 0x55, 0xaa, '0',  '1',  '2',  '3'};

  if (!prom.writeData(testData, sizeof(testData), start)) {
    cmdStatus.error("Write failed");
    return;
  }

  sleep_ms(100);

  if (!prom.is_readback_safe()) {
    // This chip uses the CE line for write control, so don't do the read
    // because it could cause a write operation that would corrupt the data.
    cmdStatus.info("Write test complete");
    return;
  }

  for (unsigned ix = 0; ix < sizeof(testData); ix++) {
    byte val = prom.readData(start + ix);
    if (val != testData[ix]) {
      cmdStatus.error("Verify failed");
      cmdStatus.setValueHex(0, "addr", start + ix);
      cmdStatus.setValueHex(1, "read", val);
      cmdStatus.setValueHex(2, "expected", testData[ix]);
      return;
    }
  }
  cmdStatus.info("Write test successful");
}

void printRetStatus(ERET status) {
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

#ifdef ENABLE_DEBUG_COMMANDS
/**
 * Runs through a range of addresses, reading a single address
 * multiple times.  Fails if all of the reads for an address do
 * not produce that same value.
 *
 * @param start - start address
 * @param end - end address
 */
void scanBlock(uint32_t start, uint32_t end) {
  enum { SCAN_TESTS = 10 };

  for (uint32_t addr = start; (addr <= end); addr++) {
    byte values[SCAN_TESTS];
    values[0] = prom.readData(addr);
    bool fail = false;
    for (int ix = 1; (ix < SCAN_TESTS); ix++) {
      values[ix] = prom.readData(addr);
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
      cmdStatus.error("Repeated reads returned different values");
      cmdStatus.setValueHex(0, "addr", addr);
      break;
    }

    if (addr == 0xffff)
      break;
  }
}

void goToAddr(uint32_t addr) {
  byte result = prom.readData(addr);
  cmdStatus.info("read: ");
  cmdStatus.setValueHex(0, "addr", addr);
  cmdStatus.setValueHex(1, "data", result);
}

/**
 * Reads a single address in the PROM multiple times and fails
 * if all of the reads do not produce the same value.
 *
 * @param addr - address to test
 */
void testAddr(uint32_t addr) {
  enum { NUM_TESTS = 100 };

  bool fail = false;
  byte value;
  byte firstValue = prom.readData(addr);
  for (int ix = 1; (ix < NUM_TESTS); ix++) {
    value = prom.readData(addr);
    if (value != firstValue) {
      fail = true;
    }
  }
  if (fail) {
    cmdStatus.error("Repeated reads returned different values");
    cmdStatus.setValueHex(0, "addr", addr);
    cmdStatus.setValueHex(1, "first read", firstValue);
    cmdStatus.setValueHex(2, "last read", value);
  } else {
    cmdStatus.info("Read test passed");
  }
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
void patternFill() {
  enum { BLOCK_SIZE = 32 };
  byte block[BLOCK_SIZE];

  printf("Filling with pattern from 0 to ");
  printHex32(prom.end());
  printf("...");

  for (uint32_t addr = 0; (addr <= prom.end()); addr += BLOCK_SIZE) {
    for (unsigned ix = 0; (ix < BLOCK_SIZE); ix += 2) {
      if ((ix & 7) == 0) {
        block[ix] = (addr >> 16) & 0xff;
        block[ix + 1] = (addr >> 8) & 0xff;
      } else {
        block[ix] = (addr + ix) & 0xff;
        block[ix + 1] = (addr + ix + 1) & 0xff;
      }
    }

    if (!prom.writeData(block, BLOCK_SIZE, addr)) {
      cmdStatus.error("Write failed");
      return;
    }
  }
}
#endif /* ENABLE_DEBUG_COMMANDS */

/************************************************
 * MAIN
 *************************************************/
uint32_t addr = 0;

void setup() {
  // Do this first so that it initializes all of the hardware pins into a
  // non-harmful state.  The Arduino or the target EEPROM could be damaged
  // if both writing to the data bus at the same time.
  prom.begin();

  // setup led pin
  gpio_init(LED_PIN);
  gpio_set_dir(LED_PIN, OUTPUT);
  gpio_put(LED_PIN, HIGH);

  stdio_init_all();
  stdio_set_translate_crlf(&stdio_usb, false);

  other_xmodem.set_log_level(XLogLevel::Debug);
}

/**
 * main loop that runs infinite times, parsing a given command and
 * executing read or write requestes.
 **/

// char line[120];

// void loop() {
//   // keep led pin high while not doing any operation
//   gpio_put(LED_PIN, HIGH);
//
//   uint32_t w;
//   uint32_t numBytes;
//
//   printf("\n>");
//   stdio_flush();
//
//   readLine(line, sizeof(line));
//   printf("\r\n");
//   byte cmd = parseCommand(line[0]);
//   char *pCursor = line + 1;
//   uint32_t start = getHex32(pCursor);
//   uint32_t end = getHex32(pCursor);
//   uint32_t val = getHex32(pCursor);
//   static uint32_t dump_next = 0;
//
//   if ((cmd != CMD_LAST_STATUS) && (cmd != CMD_INVALID)) {
//     cmdStatus.clear();
//   }
//
//   switch (cmd) {
//   case CMD_BLANK:
//     erasedBlockCheck(if_unspec(start, 0), if_unspec(end, prom.end()));
//     break;
//
//   case CMD_CHECKSUM:
//     start = if_unspec(start, 0);
//     end = if_unspec(end, prom.end());
//     w = checksumBlock(start, end);
//     printf("Checksum ");
//     printWord(start);
//     printf("-");
//     printWord(end);
//     printf(" = ");
//     printWord(w);
//     printf("\r\n");
//     break;
//
//   case CMD_DUMP:
//     start = if_unspec(start, dump_next);
//     dump_next = dumpBlock(start, if_unspec(end, start + 0xff));
//     break;
//
//   case CMD_ERASE:
//     if (start == unspec || end == unspec) {
//       printf("Erase requires explicit start, end\r\n");
//     } else {
//       printRetStatus(prom.erase(start, end));
//     }
//     break;
//
//   case CMD_FILL:
//     if (start == unspec || end == unspec || val == unspec) {
//       printf("Fill requires explicit start, end and value\r\n");
//     } else {
//       prom.resetDebugStats();
//       fillBlock(start, end, (byte)val);
//     }
//     break;
//
//   case CMD_INFO:
//     prom.printDebugStats();
//     break;
//
//   case CMD_LOCK:
//     printf("Writing the lock code to enable Software Write Protect mode: ");
//     printRetStatus(prom.enableSoftwareWriteProtect());
//     break;
//
//   case CMD_POKE:
//     prom.resetDebugStats();
//     pokeBytes(line + 1);
//     break;
//
//   case CMD_READ:
//     start = if_unspec(start, 0);
//     end = if_unspec(end, prom.end());
//     if (xmodem.SendFile(start, end - start + 1)) {
//       cmdStatus.info("Send complete.");
//       cmdStatus.setValueDec(0, "NumBytes", end - start + 1);
//     }
//     break;
//
//   case CMD_UNLOCK:
//     printf("Writing the unlock code to disable Software Write Protect mode:
//     "); printRetStatus(prom.disableSoftwareWriteProtect()); break;
//
//   case CMD_WRITE:
//     prom.resetDebugStats();
//     start = if_unspec(start, 0);
//     // numBytes = xmodem.ReceiveFile(start);
//     numBytes = xmodem.TestReceiveFile(start);
//     if (numBytes) {
//       cmdStatus.info("Success writing to EEPROM device.");
//       cmdStatus.setValueDec(0, "NumBytes", numBytes);
//     } else {
//       xmodem.Cancel();
//       // printf("not enough bytes: %d\r\n", numBytes);
//     }
//     break;
//
//   case CMD_ZAP:
//     prom.resetDebugStats();
//     zapTest(if_unspec(start, 0));
//     break;
//
// #ifdef ENABLE_DEBUG_COMMANDS
//   case CMD_SCAN:
//     scanBlock(if_unspec(start, 0), if_unspec(end, prom.end()));
//     break;
//   case CMD_GO_ADDR:
//     goToAddr(if_unspec(start, 0));
//
//   case CMD_TEST:
//     testAddr(if_unspec(start, 0));
//     break;
//
//   case CMD_PATTERN_FILL:
//     patternFill();
//     break;
// #endif /* ENABLE_DEBUG_COMMANDS */
//
//   case CMD_LAST_STATUS:
//     printf("Status of last command:\r\n");
//     break;
//
//   default:
//     printf("TommyPROM ");
//     printf(MY_VERSION);
//     printf(" - ");
//     printf("%s\r\n", prom.getName());
//     printf("\r\n");
//     printf("Valid commands are:\r\n");
//     printf("  Bsssss eeeee    - Check to see if device range is Blank/erased
//     "
//            "(all FF)\r\n");
//     printf("  Csssss eeeee    - Compute Checksum from device\r\n");
//     printf("  Dsssss eeeee    - Dump bytes from device to terminal\r\n");
//     printf("  Esssss eeeee    - Erase address range on device (needed for
//     some "
//            "Flash)\r\n");
//     printf("  Fsssss eeeee dd - Fill block on device with fixed value\r\n");
//     printf("  I               - Print debug Info\r\n");
//     printf("  L               - Lock (enable) device Software Data "
//            "Protection\r\n");
//     printf("  Psssss dd dd... - Poke (write) values to device (up to 32 "
//            "values)\r\n");
//     printf(
//         "  Rsssss eeeee    - Read from device and save to XMODEM CRC
//         file\r\n");
//     printf("  U               - Unlock (disable) device Software Data "
//            "Protection\r\n");
//     printf("  Wsssss          - Write to device from XMODEM CRC file\r\n");
//     printf("  Zsssss          - Zap (burn) a 32 byte test pattern\r\n");
// #ifdef ENABLE_DEBUG_COMMANDS
//     printf("\r\n");
//     printf("  Gsssss          - go to address\r\n");
//     printf("  Ssssss eeeee    - Scan addresses (read each 10x)\r\n");
//     printf("  Tsssss          - Test read address (read 100x)\r\n");
//     printf("  !               - Fill entire device with a test pattern\r\n");
// #endif /* ENABLE_DEBUG_COMMANDS */
//     break;
//   }
//
//   if (!cmdStatus.isClear() || (cmd == CMD_LAST_STATUS)) {
//     printf("\r\n");
//     cmdStatus.printStatus();
//   }
// }

char *readAndGetCursor() {
  stdio_flush();
  readLine(line, sizeof(line));
  return line;
}

void promptRange(uint32_t *start, uint32_t *end,
                 uint32_t default_start = unspec, uint32_t default_end = unspec,
                 bool required = false) {
  if (required) {
    printf("\r\nEnter range [start end] in hex: ");
  } else {
    printf("\r\nEnter range [start end] in hex (none for full device range): ");
  }

  char *pCursor = readAndGetCursor();
  *start = getHex32(pCursor, default_start);
  *end = getHex32(pCursor, default_end);
}

void promptRangeValue(uint32_t *start, uint32_t *end, uint32_t *value,
                      uint32_t default_start = unspec,
                      uint32_t default_end = unspec,
                      uint32_t default_value = unspec, bool required = false) {
  if (required) {
    printf("\r\nEnter [start end value] in hex: ");
  } else {
    printf("\r\nEnter range [start end] in hex (none for whole device): ");
  }

  char *pCursor = readAndGetCursor();
  *start = getHex32(pCursor, default_start);
  *end = getHex32(pCursor, default_end);
  *value = getHex32(pCursor, default_end);
}

void promptStartAndSize(uint32_t *start, uint32_t *size,
                        uint32_t default_start = unspec,
                        uint32_t default_size = unspec, bool required = false) {
  if (required) {
    printf("\r\nEnter [start size] in hex: ");
  } else {
    printf("\r\nEnter [start size] in hex (none for whole device):  ");
  }

  char *pCursor = readAndGetCursor();
  *start = getHex32(pCursor, default_start);
  *size = getHex32(pCursor, default_size);
}

void promptAddr(uint32_t *addr, uint32_t default_addr = unspec,
                bool required = false) {
  if (required) {
    printf("\r\nEnter addr in hex: ");
  } else {
    printf("\r\nEnter addr in hex (none for 0):  ");
  }

  char *pCursor = readAndGetCursor();
  *addr = getHex32(pCursor, default_addr);
}

void cmd_blank() {
  uint32_t start, end;
  promptRange(&start, &end, 0, prom.end());

  erasedBlockCheck(start, end);
}

void cmd_checksum() {
  uint32_t start, end;
  promptRange(&start, &end, 0, prom.end());

  word w = checksumBlock(start, end);
  printf("Checksum ");
  printWord(start);
  printf("-");
  printWord(end);
  printf(" = ");
  printWord(w);
  printf("\r\n");
}

void cmd_dump() {
  static uint32_t dump_next = 0;

  uint32_t start, end;
  promptRange(&start, &end, dump_next, unspec);

  // must handle end after start in case start changed
  end = if_unspec(end, start + 0xff);

  dump_next = dumpBlock(start, end);
}

void cmd_erase() {
  uint32_t start, end;
  promptRange(&start, &end, unspec, unspec, true);

  if (start == unspec || end == unspec) {
    printf("Erase requires explicit start, end\r\n");
  } else {
    printRetStatus(prom.erase(start, end));
  }
}

void cmd_fill() {
  uint32_t start, end, val;
  promptRangeValue(&start, &end, &val, unspec, unspec, unspec, true);

  if (start == unspec || end == unspec || val == unspec) {
    printf("Fill requires explicit start, end and value\r\n");
  } else {
    prom.resetDebugStats();
    fillBlock(start, end, (byte)val);
  }
}

void cmd_info() { prom.printDebugStats(); }

void cmd_lock() {
  printf("Writing the lock code to enable Software Write Protect mode: ");
  printRetStatus(prom.enableSoftwareWriteProtect());
}

void cmd_poke() {
  prom.resetDebugStats();
  printf("Enter address then data in the format [sssss dd dd...]: ");
  pokeBytes(readAndGetCursor());
}

void cmd_read() {
  uint32_t start, end, numBytes;
  promptRange(&start, &end, 0, prom.end());

  if (xmodem.SendFile(start, end - start + 1)) {
    cmdStatus.info("Send complete.");
    cmdStatus.setValueDec(0, "NumBytes", end - start + 1);
  }
}

void cmd_unlock() {
  printf("Writing the unlock code to disable Software Write Protect mode: ");
  printRetStatus(prom.disableSoftwareWriteProtect());
}

void cmd_write() {
  uint32_t start, size, numBytes;
  promptStartAndSize(&start, &size, 0, prom.getSize(), true);

  prom.resetDebugStats();

  numBytes = xmodem.TestReceiveFile(start, size);

  if (numBytes) {
    cmdStatus.info("Success writing to EEPROM device.");
    cmdStatus.setValueDec(0, "NumBytes", numBytes);
  } else {
    xmodem.Cancel();
  }
}

void cmd_zap() {
  uint32_t addr;
  promptAddr(&addr, 0);

  prom.resetDebugStats();
  zapTest(addr);
}

void cmd_scan() {
  uint32_t start, end;
  promptRange(&start, &end, 0, prom.end());
  scanBlock(start, end);
}

void cmd_go_addr() {
  uint32_t addr;
  promptAddr(&addr, 0);
  goToAddr(addr);
}
void cmd_test() {
  uint32_t addr;
  promptAddr(&addr, 0);
  testAddr(addr);
}
void cmd_pattern_fill() { patternFill(); }
void cmd_last_status() {
  printf("Status of last command:\r\n\r\n");
  cmdStatus.printStatus();
}

static Command debug_commands[] = {
    {'G', "Go to address", cmd_go_addr},
    {'S', "Scan addresses (read each 10x)", cmd_scan},
    {'T', "Test read address (read 100x)", cmd_test},
    {'!', "Fill entire device with a test pattern", cmd_pattern_fill},
};

void debug_menu() {
  while (true) {
    Command *command = command_prompt(menu_commands, "Main Menu");
    if (command && command->action)
      command->action();
  }
}

static Command menu_commands[] = {
    {'B', "Check to see if device range is Blank/erased (all FF)", cmd_blank},
    {'C', "Compute Checksum from device", cmd_checksum},
    {'D', "Dump bytes from device to terminal", cmd_dump},
    {'E', "Erase address range on device (needed for some Flash)", cmd_erase},
    {'F', "Fill block on device with fixed value", cmd_fill},
    {'I', "Print debug Info", cmd_info},
    {'L', "Lock (enable) device Software Data Protection", cmd_lock},
    {'P', "Poke (write) values to device (up to 32 values)", cmd_poke},
    {'R', "Read from device and save to XMODEM CRC file", cmd_read},
    {'U', "Unlock (disable) device Software Data Protection", cmd_unlock},
    {'W', "Write to device from XMODEM CRC file", cmd_write},
    {'Z', "Zap (burn) a 32 byte test pattern", cmd_zap},
    {'O', "Other/Debug menu", debug_menu},
    {0}};

void new_loop() {
  printf("CustomPROM - %s\r\n", prom.getName());

  // Print current settings
  // show_settings();
  printf("\r\n");

  while (true) {
    Command *command = command_prompt(menu_commands, "Main Menu");
    if (command && command->action)
      command->action();
  }
}

int main() {
  bi_decl(bi_program_description("customPROM - ROM programming tool"));

  setup();

  while (true) {
    // sleep until usb is available
    while (!stdio_usb_connected())
      sleep_ms(100);
    new_loop();
  }
}
