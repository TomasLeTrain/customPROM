#include "custom_stdio.hpp"
#include <cstdio>
#include <pico/stdio.h>

const static uint STDIO_BUFFER_MAX_SIZE = 256;

static uint8_t stdio_buffer[STDIO_BUFFER_MAX_SIZE];
static uint stdio_buffer_read = 0;
static uint stdio_buffer_write = 0;
static uint stdio_buffer_size = 0;

static void checkAvailableCallback(void *ptr) {
  int32_t curr_char = stdio_getchar_timeout_us(0);

  while (curr_char != PICO_ERROR_TIMEOUT) {
    printf("c %d; ", curr_char);
    stdio_buffer[stdio_buffer_write] = curr_char;

    if (stdio_buffer_size < STDIO_BUFFER_MAX_SIZE) {
      stdio_buffer_size++;
    } else {
      // advance read to keep in size
      stdio_buffer_read = (stdio_buffer_read + 1) % STDIO_BUFFER_MAX_SIZE;
    }

    stdio_buffer_write = (stdio_buffer_write + 1) % STDIO_BUFFER_MAX_SIZE;

    curr_char = stdio_getchar_timeout_us(0);
  }
}

void customStdioInit() {
  stdio_set_chars_available_callback(checkAvailableCallback, nullptr);
}

size_t customStdioAvailable() { return stdio_buffer_size; }
int customStdioRead() {
  if (stdio_buffer_size <= 0)
    return -1;

  uint8_t data = stdio_buffer[stdio_buffer_read];

  stdio_buffer_read = (stdio_buffer_read + 1) % STDIO_BUFFER_MAX_SIZE;
  stdio_buffer_size--;

  return data;
}
