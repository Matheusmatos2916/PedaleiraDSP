#include "bitcrusher.h"

#include <math.h>
#include <stddef.h>

void bitcrusher_apply(int16_t *samples, size_t sample_count, uint32_t bits) {
    if (!samples || sample_count == 0) {
        return;
    }

    uint32_t safe_bits = bits;
    if (safe_bits < 1) safe_bits = 1;
    if (safe_bits > 16) safe_bits = 16;

    const uint32_t levels = (1u << safe_bits) - 1u;

    for (size_t i = 0; i < sample_count; ++i) {
        float sample = samples[i] / 32768.0f;
        float quantized = roundf(sample * (float)levels) / (float)levels;
        if (quantized > 1.0f) quantized = 1.0f;
        if (quantized < -1.0f) quantized = -1.0f;
        samples[i] = (int16_t)(quantized * 32767.0f);
    }
}
