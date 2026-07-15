#include "command.hpp"

Command *command_prompt(Command *items, const char *prompt, bool allow_return) {
  int i;
  while (true) {
    // Print prompt and command list

    printf("%s:\r\n", prompt);
    i = 0;
    while (items[i].key)
      items[i++].print();

    printf("\r\nEnter command");
    if (allow_return)
      printf(" (q to return)");
    printf(": ");

    stdio_flush();
    const char *line = readLine();

    if (allow_return && line[0] == 'q') {
      printf("\r\n");
      return NULL;
    }

    i = 0;
    while (items[i].key && items[i].key != line[0])
      i++;
    if (items[i].key)
      break;

    printf("Invalid command, try again..\r\n\r\n");
  }
  printf("\r\n");
  return &items[i];
}

Command *command_prompt(Command *items, const char *prompt) {
  return command_prompt(items, prompt, false);
}

int option_prompt(char options[][LFS_NAME_MAX + 1], const char *prompt,
                  bool allow_return) {
  int i;
  while (true) {
    // Print prompt and command list
    printf("%s:\r\n", prompt);
    i = 0;
    while (options[i][0])
      printf("\t%c = %s\r\n", (char)(i < 10 ? 0x30 + i : 0x61 + (i - 10)),
             options[i++]);

    printf("\r\nEnter selection");
    if (allow_return)
      printf(" (q to return)");
    printf(": ");

    stdio_flush();
    const char *line = readLine();
    int c = line[0];

    i = -1;
    if (allow_return && c == 'q')
      break;
    if (c >= '0' && c <= '9')
      i = c - int('0');
    else if (c >= 'a' && c <= 'z')
      i = c - int('a') + 10;
    if (i >= 0)
      break;

    printf("Invalid selection, try again..\r\n\r\n");
  }
  printf("\r\n");
  return i;
}

int option_prompt(char options[][LFS_NAME_MAX + 1], const char *prompt) {
  return option_prompt(options, prompt, false);
}
