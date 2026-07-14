#pragma once

#include <cstdint>
#include <pico.h>

using byte = uint8_t;
using word = uint16_t;

#define LOW 0u
#define HIGH 1u

#define INPUT 0u
#define OUTPUT 1u

// sleeps for at least 50 ns (assuming 125Mhz clock - 8 ns per clock cycle)
static void sleep_ns_50() { busy_wait_at_least_cycles(50 / 8); }

// sleeps for at least 200 ns (assuming 125Mhz clock - 8 ns per clock cycle)
static void sleep_ns_200() { busy_wait_at_least_cycles(200 / 8); }

// sleeps for at least 500 ns (assuming 125Mhz clock - 8 ns per clock cycle)
static void sleep_ns_500() { busy_wait_at_least_cycles(500 / 8); }

static const uint LED_PIN = 25;
