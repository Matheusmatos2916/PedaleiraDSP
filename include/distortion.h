#ifndef DISTORTION_H
#define DISTORTION_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void distortion_apply(int16_t *samples, size_t sample_count, float threshold);

#ifdef __cplusplus
}
#endif

#endif
