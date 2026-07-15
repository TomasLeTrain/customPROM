#pragma once

#include "pico/stdlib.h"
#include "Utils.hpp"
#include <functional>
#include <stdio.h>

typedef struct Command {
  char key;
  const char *name;
  std::function<void(void)> action;
  void print() { printf("\t%c = %s\r\n", key, name); };
} command_t;

Command *command_prompt(Command *items, const char *prompt, bool allow_return);

Command *command_prompt(Command *items, const char *prompt);

int option_prompt(char options[][256], const char *prompt,
                  bool allow_return);

int option_prompt(char options[][256], const char *prompt);
