#pragma once

#include "pico/stdlib.h"
#include "utils.h"
#include <lfs.h>
#include <stdio.h>

typedef void (*command_action_t)();

typedef struct Command {
  char key;
  const char *name;
  command_action_t action;
  void print() { printf("\t%c = %s\r\n", key, name); };
} command_t;

Command *command_prompt(Command *items, const char *prompt, bool allow_return);

Command *command_prompt(Command *items, const char *prompt);

int option_prompt(char options[][LFS_NAME_MAX + 1], const char *prompt,
                  bool allow_return);

int option_prompt(char options[][LFS_NAME_MAX + 1], const char *prompt);
