#ifndef BITCRUSHER_H
#define BITCRUSHER_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void bitcrusher_apply(int16_t *samples, size_t sample_count, uint32_t bits);

#ifdef __cplusplus
}
#endif

#endif
