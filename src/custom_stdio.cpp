#include "custom_stdio.hpp"
#include <pico/stdio.h>

static uint8_t stdio_buffer[256];
static uint8_t stdio_buffer_l = 0;
static uint8_t stdio_buffer_r = 0;
static uint8_t stdio_buffer_size = 0;

static void checkAvailableCallback(void *ptr) {
  uint32_t curr_char = stdio_getchar_timeout_us(100);

  while (curr_char != PICO_ERROR_TIMEOUT) {
    stdio_buffer[stdio_buffer_r] = curr_char;
    stdio_buffer_size++;
    stdio_buffer_r++;
    curr_char = stdio_getchar_timeout_us(100);
  }
}

void customStdioInit() {
  stdio_set_chars_available_callback(checkAvailableCallback, nullptr);
}
size_t customStdioAvailable() { return stdio_buffer_size; }
int customStdioRead() {
  if (customStdioAvailable() == 0)
    return -1;

  uint8_t data = stdio_buffer[stdio_buffer_l];

  stdio_buffer_l++;
  stdio_buffer_size--;

  return data;
}
