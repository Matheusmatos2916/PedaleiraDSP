#include "overdrive.h"

#include <math.h>
#include <stddef.h>

void overdrive_apply(int16_t *samples, size_t sample_count, float drive) {
    if (!samples || sample_count == 0) {
        return;
    }

    const float gain = drive > 0.0f ? drive : 2.0f;

    for (size_t i = 0; i < sample_count; ++i) {
        float sample = samples[i] / 32768.0f;
        float driven = tanhf(sample * gain);
        samples[i] = (int16_t)(driven * 32767.0f);
    }
}
