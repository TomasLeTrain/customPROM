#include "Command.hpp"
#include "Commands.hpp"
#include "CustomProm.hpp"
#include "Devices/PromDeviceSST39SF.hpp"
#include "Utils.hpp"
#include <pico/binary_info/code.h>

void debug_menu(Commands *commands) {
  Command debug_commands[] = {
      {'G', "Go to address", [=] { commands->cmd_go_addr(); }},
      {'S', "Scan addresses (read each 10x)", [=] { commands->cmd_scan(); }},
      {'T', "Test read address (read 100x)", [=] { commands->cmd_scan(); }},
      {'!', "Fill entire device with a test pattern",
       [=] { commands->cmd_pattern_fill(); }},
      {0}};
  while (true) {
    // while not doing any operation have led pin high
    gpio_put(LED_PIN, HIGH);

    Command *command = command_prompt(debug_commands, "Debug Menu", true);
    if (!command)
      break;
    if (command->action)
      command->action();
  }
}

void util_menu(Commands *commands) {
  Command utils_commands[] = {
      {'B', "Check to see if device range is Blank/erased (all FF)",
       [=] { commands->cmd_blank(); }},
      {'C', "Compute Checksum from device", [=] { commands->cmd_checksum(); }},
      {'D', "Dump bytes from device to terminal",
       [=] { commands->cmd_dump(); }},
      {'E', "Erase address range on device (needed for some Flash)",
       [=] { commands->cmd_erase(); }},
      {'F', "Fill block on device with fixed value",
       [=] { commands->cmd_fill(); }},
      {'I', "Print debug Info", [=] { commands->cmd_info(); }},
      {'L', "Lock (enable) device Software Data Protection",
       [=] { commands->cmd_lock(); }},
      {'P', "Poke (write) values to device (up to 32 values)",
       [=] { commands->cmd_poke(); }},
      {'U', "Unlock (disable) device Software Data Protection",
       [=] { commands->cmd_unlock(); }},
      {'Z', "Zap (burn) a 32 byte test pattern", [=] { commands->cmd_zap(); }},
      {0}};

  while (true) {
    // while not doing any operation have led pin high
    gpio_put(LED_PIN, HIGH);

    Command *command = command_prompt(utils_commands, "Utils Menu", true);
    if (!command)
      break;
    if (command->action)
      command->action();
  }
}

int main() {
  bi_decl(bi_program_description("customPROM - ROM programming tool"));

  CustomProm *custom_prom = new CustomProm();
  custom_prom->promInit(new PromDeviceSST39SF(128 * 1024L, 10, true));

  // Do this first so that it initializes all of the hardware pins into a
  // non-harmful state.  The Arduino or the target EEPROM could be damaged
  // if both writing to the data bus at the same time.
  custom_prom->getProm()->begin();

  // setup led pin
  gpio_init(LED_PIN);
  gpio_set_dir(LED_PIN, OUTPUT);
  gpio_put(LED_PIN, HIGH);

  stdio_init_all();
  stdio_set_translate_crlf(&stdio_usb, false);

  custom_prom->loggerInit(new Logger(LogLevel::Debug));

  custom_prom->xmodemInit(new XMODEM(custom_prom->getLogger(), XMode::CRC));
  custom_prom->getXmodem()->set_using_1k(true);

  Commands *commands = new Commands(custom_prom);

  Command menu_commands[] = {
      {'R', "Read from device", [=] { commands->cmd_read(); }},
      {'W', "Write to device", [=] { commands->cmd_write(); }},
      {'L', "Dump logs", [=] { commands->cmd_dump_log(); }},
      {'U', "Utils menu", [=] { util_menu(commands); }},
      {'D', "Debug menu", [=] { debug_menu(commands); }},
      {0}};

  while (true) {
    // sleep until usb is available
    while (!stdio_usb_connected())
      sleep_ms(100);

    printf("CustomPROM - %s\r\n", custom_prom->getProm()->getName());

    // printf("\r\n");

    while (true) {
      // while not doing any operation have led pin high
      gpio_put(LED_PIN, HIGH);

      Command *command = command_prompt(menu_commands, "Main Menu");
      if (command && command->action)
        command->action();
    }
  }

  delete commands;
  delete custom_prom;
}
