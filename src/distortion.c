#include "distortion.h"

#include <math.h>
#include <stddef.h>

static float clampf(float value, float min_value, float max_value) {
    return value < min_value ? min_value : (value > max_value ? max_value : value);
}

void distortion_apply(int16_t *samples, size_t sample_count, float threshold) {
    if (!samples || sample_count == 0) {
        return;
    }

    const float clip = threshold > 0.0f ? threshold : 0.75f;

    for (size_t i = 0; i < sample_count; ++i) {
        float sample = samples[i] / 32768.0f;
        sample = clampf(sample, -clip, clip);
        samples[i] = (int16_t)(sample * 32767.0f);
    }
}
