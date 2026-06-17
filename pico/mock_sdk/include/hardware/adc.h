#pragma once

#include <stdint.h>

static inline void adc_init(void) {}
static inline void adc_gpio_init(uint32_t pin) { (void)pin; }
static inline void adc_select_input(uint32_t input) { (void)input; }
static inline uint16_t adc_read(void) { return 2048; }
