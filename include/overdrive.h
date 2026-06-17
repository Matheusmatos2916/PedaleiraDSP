#ifndef OVERDRIVE_H
#define OVERDRIVE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void overdrive_apply(int16_t *samples, size_t sample_count, float drive);

#ifdef __cplusplus
}
#endif

#endif
