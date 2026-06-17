#include "dsp.h"

#include <stddef.h>
#include <string.h>

#include "bitcrusher.h"
#include "delay.h"
#include "distortion.h"
#include "fuzz.h"
#include "overdrive.h"

static const char *effect_names[] = {
    "distortion",
    "overdrive",
    "fuzz",
    "delay",
    "bitcrusher"
};

EffectType dsp_effect_from_name(const char *name) {
    if (name == NULL) {
        return EFFECT_DISTORTION;
    }
    if (strcmp(name, "distortion") == 0) return EFFECT_DISTORTION;
    if (strcmp(name, "overdrive") == 0) return EFFECT_OVERDRIVE;
    if (strcmp(name, "fuzz") == 0) return EFFECT_FUZZ;
    if (strcmp(name, "delay") == 0) return EFFECT_DELAY;
    if (strcmp(name, "bitcrusher") == 0) return EFFECT_BITCRUSHER;
    return (EffectType)-1;
}

const char *dsp_effect_name(EffectType effect) {
    if (effect < EFFECT_DISTORTION || effect > EFFECT_BITCRUSHER) {
        return "unknown";
    }
    return effect_names[effect];
}

int dsp_apply_effect(WavAudio *audio, EffectType effect, const EffectParams *params) {
    if (!audio || !audio->samples || audio->num_samples == 0) {
        return -1;
    }

    if (params == NULL) {
        return -1;
    }

    switch (effect) {
        case EFFECT_DISTORTION:
            distortion_apply(audio->samples, audio->num_samples, params->threshold > 0.0f ? params->threshold : 0.75f);
            break;
        case EFFECT_OVERDRIVE:
            overdrive_apply(audio->samples, audio->num_samples, params->drive > 0.0f ? params->drive : 2.0f);
            break;
        case EFFECT_FUZZ:
            fuzz_apply(audio->samples, audio->num_samples, params->drive > 0.0f ? params->drive : 4.0f);
            break;
        case EFFECT_DELAY:
            delay_apply(audio->samples, audio->num_samples, audio->sample_rate,
                        params->delay_samples > 0 ? params->delay_samples : (uint32_t)(audio->sample_rate * 0.75f),
                        params->mix >= 0.0f ? params->mix : 0.50f);
            break;
        case EFFECT_BITCRUSHER:
            bitcrusher_apply(audio->samples, audio->num_samples, params->bits > 0 ? params->bits : 8);
            break;
        default:
            return -1;
    }

    return 0;
}
