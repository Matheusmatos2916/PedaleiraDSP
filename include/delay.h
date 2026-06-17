#ifndef DELAY_H
#define DELAY_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void delay_apply(int16_t *samples, size_t sample_count, uint32_t sample_rate, uint32_t delay_samples, float mix);

#ifdef __cplusplus
}
#endif

#endif
