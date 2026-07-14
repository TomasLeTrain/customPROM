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


// TODO: move readline stuff to utils
#include "command.hpp"
#include "commands.h"
#include "globalInstances.h"
#include "utils.h"
#include <pico/binary_info/code.h>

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

static Command debug_commands[] = {
    {'G', "Go to address", cmd_go_addr},
    {'S', "Scan addresses (read each 10x)", cmd_scan},
    {'T', "Test read address (read 100x)", cmd_test},
    {'!', "Fill entire device with a test pattern", cmd_pattern_fill},
};

void debug_menu() {
  while (true) {
    Command *command = command_prompt(debug_commands, "Debug Menu");
    if (command && command->action)
      command->action();
  }
}

static Command utils_commands[] = {
    {'B', "Check to see if device range is Blank/erased (all FF)", cmd_blank},
    {'C', "Compute Checksum from device", cmd_checksum},
    {'D', "Dump bytes from device to terminal", cmd_dump},
    {'E', "Erase address range on device (needed for some Flash)", cmd_erase},
    {'F', "Fill block on device with fixed value", cmd_fill},
    {'I', "Print debug Info", cmd_info},
    {'L', "Lock (enable) device Software Data Protection", cmd_lock},
    {'P', "Poke (write) values to device (up to 32 values)", cmd_poke},
    {'U', "Unlock (disable) device Software Data Protection", cmd_unlock},
    {'Z', "Zap (burn) a 32 byte test pattern", cmd_zap},
};

void util_menu() {
  while (true) {
    Command *command = command_prompt(utils_commands, "Utils Menu");
    if (command && command->action)
      command->action();
  }
}

static Command menu_commands[] = {{'R', "Read from device", cmd_read},
                                  {'W', "Write to device", cmd_write},
                                  {'U', "Utils menu", util_menu},
                                  {'D', "Debug menu", debug_menu},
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
