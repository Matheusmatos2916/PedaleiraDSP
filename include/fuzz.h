#ifndef FUZZ_H
#define FUZZ_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void fuzz_apply(int16_t *samples, size_t sample_count, float drive);

#ifdef __cplusplus
}
#endif

#endif
