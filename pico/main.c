#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "pico/stdlib.h"
#include "wav.h"
#include "dsp.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static float pseudo_noise(uint32_t *seed) {
    *seed = *seed * 1664525u + 1013904223u;
    return ((float)(*seed & 0xFFFFu) / 65535.0f) * 2.0f - 1.0f;
}

static float note_frequency(float note) {
    return 440.0f * powf(2.0f, (note - 69.0f) / 12.0f);
}

static float chord_amplitude(float t, float duration, float attack, float release) {
    if (t < attack) {
        return t / attack;
    }
    if (t > duration - release) {
        return (duration - t) / release;
    }
    return 1.0f;
}

static float soft_clip(float x) {
    return x / (1.0f + fabsf(x));
}

static float ks_pluck(float *delay_line, size_t delay_len, size_t *write_pos, float *last_out, float excitation, float decay) {
    if (!delay_line || !write_pos || !last_out) {
        return 0.0f;
    }

    const size_t read_pos = (*write_pos + delay_len - 1) % delay_len;
    const size_t read_pos2 = (*write_pos + delay_len - 2) % delay_len;
    const float delayed = delay_line[read_pos];
    const float delayed2 = delay_line[read_pos2];
    const float filtered = 0.50f * delayed + 0.50f * delayed2;
    const float out = (filtered * decay) + excitation;

    delay_line[*write_pos] = out;
    *last_out = delayed;
    *write_pos = (*write_pos + 1) % delay_len;

    return out;
}

static void init_ks_line(float *delay_line, size_t delay_len, uint32_t *noise_seed) {
    for (size_t i = 0; i < delay_len; ++i) {
        delay_line[i] = pseudo_noise(noise_seed) * 0.25f;
    }
}

static void generate_demo_tone(int16_t *samples, uint32_t sample_rate, uint32_t num_samples, uint32_t *seed) {
    const float base_note = 82.41f;
    const float chord[] = {base_note, base_note * 1.25f, base_note * 1.5f};

    for (uint32_t i = 0; i < num_samples; ++i) {
        const float t = (float)i / (float)sample_rate;
        float sample = 0.0f;

        for (size_t c = 0; c < 3; ++c) {
            const float freq = chord[c] * (1.0f + 0.02f * (float)c);
            const float env = (t < 0.05f) ? t / 0.05f : 1.0f;
            const float harmonic = 0.35f * sinf(2.0f * (float)M_PI * freq * t) +
                                   0.18f * sinf(4.0f * (float)M_PI * freq * t * 0.97f) +
                                   0.08f * sinf(6.0f * (float)M_PI * freq * t * 0.98f);
            sample += env * harmonic * (1.0f - 0.10f * (float)c);
        }

        sample += 0.04f * pseudo_noise(seed);
        sample = soft_clip(sample * 0.80f);
        samples[i] = (int16_t)(sample * 32767.0f);
    }
}

int main(int argc, char **argv) {
    if (argc > 1 && strcmp(argv[1], "demo") == 0) {
        const uint32_t sample_rate = 44100;
        const uint32_t duration_ms = 10000;
        const uint32_t num_samples = sample_rate * duration_ms / 1000;
        uint32_t seed = 0x12345678u;

        int16_t *base = (int16_t *)malloc(num_samples * sizeof(int16_t));
        if (!base) {
            fprintf(stderr, "Falha ao alocar buffer base para demo\n");
            return 1;
        }

        generate_demo_tone(base, sample_rate, num_samples, &seed);

        const char *effect_names[] = {"distortion", "overdrive", "fuzz", "delay", "bitcrusher"};
        const EffectType effect_order[] = {EFFECT_DISTORTION, EFFECT_OVERDRIVE, EFFECT_FUZZ, EFFECT_DELAY, EFFECT_BITCRUSHER};

        printf("Modo demo iniciado: 10 segundos por efeito\n");
        for (size_t i = 0; i < sizeof(effect_order) / sizeof(effect_order[0]); ++i) {
            int16_t *chunk = (int16_t *)malloc(num_samples * sizeof(int16_t));
            if (!chunk) {
                fprintf(stderr, "Falha ao alocar chunk para %s\n", effect_names[i]);
                free(base);
                return 2;
            }

            memcpy(chunk, base, num_samples * sizeof(int16_t));
            WavAudio audio = { sample_rate, num_samples, chunk };
            EffectParams params;
            memset(&params, 0, sizeof(params));
            params.type = effect_order[i];
            params.threshold = 0.70f;
            params.drive = (effect_order[i] == EFFECT_FUZZ) ? 4.0f : 2.0f;
            params.mix = 0.45f;
            params.delay_samples = sample_rate / 4;
            params.bits = 6;

            printf("[demo] aplicando %s...\n", effect_names[i]);
            if (dsp_apply_effect(&audio, effect_order[i], &params) != 0) {
                fprintf(stderr, "Falha ao aplicar %s\n", effect_names[i]);
                free(chunk);
                free(base);
                return 3;
            }

            char path[64];
            snprintf(path, sizeof(path), "demo_%s.wav", effect_names[i]);
            if (!wav_save(path, &audio)) {
                fprintf(stderr, "Falha ao salvar %s\n", path);
                free(chunk);
                free(base);
                return 4;
            }

            printf("[demo] salvo %s\n", path);
            free(chunk);
        }

        free(base);
        printf("Demo concluido. Abra os arquivos WAV gerados no diretório atual.\n");
        return 0;
    }

    stdio_init_all();

    const uint32_t sample_rate = 44100;
    const uint32_t duration_ms = 8000;
    const uint32_t num_samples = sample_rate * duration_ms / 1000;
    uint32_t noise_seed = 0xA5A55A5Au;

    int16_t *samples = (int16_t *)malloc(num_samples * sizeof(int16_t));
    if (!samples) {
        fprintf(stderr, "Falha ao alocar buffer de áudio\n");
        return 1;
    }

    const float chord_progression[] = {52.0f, 55.0f, 60.0f, 64.0f, 69.0f, 67.0f, 65.0f, 62.0f};
    const float chord_gains[] = {0.92f, 0.90f, 0.88f, 0.90f, 0.92f, 0.89f, 0.87f, 0.88f};

    enum { MAX_DELAY = 2048 };
    float delay_a[MAX_DELAY] = {0};
    float delay_b[MAX_DELAY] = {0};
    float delay_c[MAX_DELAY] = {0};
    size_t pos_a = 0, pos_b = 0, pos_c = 0;
    float last_a = 0.0f, last_b = 0.0f, last_c = 0.0f;
    size_t delay_len_a = 0, delay_len_b = 0, delay_len_c = 0;
    int previous_chord = -1;

    for (uint32_t i = 0; i < num_samples; ++i) {
        const float t = (float)i / (float)sample_rate;
        int chord_index = (int)(t / 0.9f);
        if (chord_index >= (int)(sizeof(chord_progression) / sizeof(chord_progression[0]))) {
            chord_index = (int)(sizeof(chord_progression) / sizeof(chord_progression[0])) - 1;
        }

        const float note_a = note_frequency(chord_progression[chord_index]);
        const float note_b = note_frequency(chord_progression[chord_index] + 4.0f);
        const float note_c = note_frequency(chord_progression[chord_index] + 7.0f);
        const float local_t = fmodf(t - chord_index * 0.9f, 0.9f);
        const float gain = chord_gains[chord_index] * chord_amplitude(local_t, 0.9f, 0.02f, 0.20f);

        if (chord_index != previous_chord) {
            delay_len_a = (size_t)fmaxf(2.0f, (float)sample_rate / note_a);
            delay_len_b = (size_t)fmaxf(2.0f, (float)sample_rate / note_b);
            delay_len_c = (size_t)fmaxf(2.0f, (float)sample_rate / note_c);
            init_ks_line(delay_a, delay_len_a, &noise_seed);
            init_ks_line(delay_b, delay_len_b, &noise_seed);
            init_ks_line(delay_c, delay_len_c, &noise_seed);
            pos_a = pos_b = pos_c = 0;
            last_a = last_b = last_c = 0.0f;
            previous_chord = chord_index;
        }

        const float burst_env = (local_t < 0.03f) ? (1.0f - local_t / 0.03f) : 0.0f;
        const float excite = burst_env * (0.18f + 0.12f * pseudo_noise(&noise_seed));
        float sample = 0.55f * ks_pluck(delay_a, delay_len_a, &pos_a, &last_a, excite * gain, 0.995f) +
                       0.30f * ks_pluck(delay_b, delay_len_b, &pos_b, &last_b, excite * gain * 0.90f, 0.995f) +
                       0.15f * ks_pluck(delay_c, delay_len_c, &pos_c, &last_c, excite * gain * 0.84f, 0.995f);

        const float harmonic = 0.22f * sinf(2.0f * (float)M_PI * note_a * t) +
                               0.12f * sinf(4.0f * (float)M_PI * note_a * t) +
                               0.06f * sinf(6.0f * (float)M_PI * note_a * t);
        sample += harmonic * gain * 0.35f;
        sample += 0.08f * pseudo_noise(&noise_seed) * burst_env;
        sample = soft_clip(sample * 0.85f);

        samples[i] = (int16_t)(sample * 32767.0f);
    }

    WavAudio audio = { sample_rate, num_samples, samples };
    if (!wav_save("simulado_pico.wav", &audio)) {
        fprintf(stderr, "Falha ao salvar o arquivo WAV\n");
        free(samples);
        return 2;
    }

    printf("Arquivo WAV gerado: simulado_pico.wav\n");
    printf("Abra o arquivo em um player para ouvir a simulação\n");

    free(samples);
    return 0;
}
