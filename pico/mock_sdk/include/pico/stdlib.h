#pragma once

#include <stdio.h>
#include <stdint.h>
#include <windows.h>

static inline void stdio_init_all(void) {}
static inline void sleep_ms(uint32_t ms) { Sleep(ms); }
