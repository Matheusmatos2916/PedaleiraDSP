#include "delay.h"

#include <stddef.h>
#include <stdlib.h>

static float clampf(float value, float min_value, float max_value) {
    return value < min_value ? min_value : (value > max_value ? max_value : value);
}

void delay_apply(int16_t *samples, size_t sample_count, uint32_t sample_rate, uint32_t delay_samples, float mix) {
    if (!samples || sample_count == 0) {
        return;
    }

    const size_t capacity = (size_t)sample_rate * 2 + 1;
    const size_t safe_delay = delay_samples > 0 ? (size_t)delay_samples : 1;
    const size_t effective_delay = safe_delay < capacity ? safe_delay : capacity - 1;
    float *buffer = (float *)calloc(capacity, sizeof(float));
    size_t write_pos = 0;

    if (!buffer) {
        return;
    }

    for (size_t i = 0; i < sample_count; ++i) {
        float dry = samples[i] / 32768.0f;
        size_t read_pos = (write_pos + capacity - effective_delay) % capacity;
        float delayed = buffer[read_pos];
        float wet = dry * (1.0f - mix) + delayed * mix;
        wet = clampf(wet, -1.0f, 1.0f);
        buffer[write_pos] = dry;
        write_pos = (write_pos + 1) % capacity;
        samples[i] = (int16_t)(wet * 32767.0f);
    }

    free(buffer);
}
