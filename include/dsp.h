#ifndef DSP_H
#define DSP_H

#include "wav.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    EFFECT_DISTORTION,
    EFFECT_OVERDRIVE,
    EFFECT_FUZZ,
    EFFECT_DELAY,
    EFFECT_BITCRUSHER
} EffectType;

typedef struct {
    EffectType type;
    float threshold;
    float drive;
    float mix;
    uint32_t delay_samples;
    uint32_t bits;
} EffectParams;

EffectType dsp_effect_from_name(const char *name);
const char *dsp_effect_name(EffectType effect);
int dsp_apply_effect(WavAudio *audio, EffectType effect, const EffectParams *params);

#ifdef __cplusplus
}
#endif

#endif
