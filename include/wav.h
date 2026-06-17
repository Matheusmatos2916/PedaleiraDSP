#ifndef WAV_H
#define WAV_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint32_t sample_rate;
    uint32_t num_samples;
    int16_t *samples;
} WavAudio;

WavAudio *wav_load(const char *path);
int wav_save(const char *path, const WavAudio *audio);
void wav_free(WavAudio *audio);

#ifdef __cplusplus
}
#endif

#endif
