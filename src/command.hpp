#pragma once

#include "pico/stdlib.h"
#include <lfs.h>
#include <stdio.h>

typedef void (*command_action_t)();

typedef struct Command {
  char key;
  const char *name;
  command_action_t action;
  void print() { printf("\t%c = %s\r\n", key, name); };
} command_t;

char line[120];

// Read a line of data from the serial connection.
char *readLine(char *buffer, int len) {
  for (int ix = 0; (ix < len); ix++) {
    buffer[ix] = 0;
  }

  // read serial data until linebreak or buffer is full
  char c = ' ';
  int ix = 0;
  do {
    if (int read_char = getchar(); read_char != PICO_ERROR_TIMEOUT) {
      c = read_char;
      // backspace character
      if (c == '\b' || c == 0x7f) {
        if (ix > 0) {
          --ix;
          // print sequence to visually erase character
          printf("\b \b");
        }
      } else {
        if (ix < len - 1) {
          // normal character
          buffer[ix++] = c;
          putchar(c);
        }
      }
    }
  } while ((c != '\n') && (c != '\r'));

  buffer[ix - 1] = 0;
  return buffer;
}

static Command *command_prompt(Command *items, const char *prompt,
                               bool allow_return) {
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
    readLine(line, sizeof(line));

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

static Command *command_prompt(Command *items, const char *prompt) {
  return command_prompt(items, prompt, false);
}

static int option_prompt(char options[][LFS_NAME_MAX + 1], const char *prompt,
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
    readLine(line, sizeof(line));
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
static int option_prompt(char options[][LFS_NAME_MAX + 1], const char *prompt) {
  return option_prompt(options, prompt, false);
}
