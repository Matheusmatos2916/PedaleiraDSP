#include "wav.h"

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

static uint16_t read_u16_le(FILE *fp) {
    unsigned char bytes[2];
    fread(bytes, 1, 2, fp);
    return (uint16_t)bytes[0] | ((uint16_t)bytes[1] << 8);
}

static uint32_t read_u32_le(FILE *fp) {
    unsigned char bytes[4];
    fread(bytes, 1, 4, fp);
    return (uint32_t)bytes[0] |
           ((uint32_t)bytes[1] << 8) |
           ((uint32_t)bytes[2] << 16) |
           ((uint32_t)bytes[3] << 24);
}

static int16_t read_i16_le(FILE *fp) {
    unsigned char bytes[2];
    fread(bytes, 1, 2, fp);
    return (int16_t)(bytes[0] | ((int16_t)bytes[1] << 8));
}

static int write_u16_le(FILE *fp, uint16_t value) {
    unsigned char bytes[2] = {(unsigned char)(value & 0xFF), (unsigned char)((value >> 8) & 0xFF)};
    return fwrite(bytes, 1, 2, fp) == 2;
}

static int write_u32_le(FILE *fp, uint32_t value) {
    unsigned char bytes[4] = {
        (unsigned char)(value & 0xFF),
        (unsigned char)((value >> 8) & 0xFF),
        (unsigned char)((value >> 16) & 0xFF),
        (unsigned char)((value >> 24) & 0xFF)
    };
    return fwrite(bytes, 1, 4, fp) == 4;
}

static int write_i16_le(FILE *fp, int16_t value) {
    unsigned char bytes[2] = {(unsigned char)(value & 0xFF), (unsigned char)((value >> 8) & 0xFF)};
    return fwrite(bytes, 1, 2, fp) == 2;
}

WavAudio *wav_load(const char *path) {
    FILE *fp = fopen(path, "rb");
    if (!fp) {
        return NULL;
    }

    char riff[4];
    char wave[4];
    char fmt_chunk[4];
    uint32_t riff_size = 0;

    if (fread(riff, 1, 4, fp) != 4 ||
        fread(&riff_size, 1, 4, fp) != 4 ||
        fread(wave, 1, 4, fp) != 4 ||
        memcmp(riff, "RIFF", 4) != 0 ||
        memcmp(wave, "WAVE", 4) != 0) {
        fclose(fp);
        return NULL;
    }

    if (fread(fmt_chunk, 1, 4, fp) != 4 || memcmp(fmt_chunk, "fmt ", 4) != 0) {
        fclose(fp);
        return NULL;
    }

    uint32_t subchunk1_size = read_u32_le(fp);
    uint16_t audio_format = read_u16_le(fp);
    uint16_t channels = read_u16_le(fp);
    uint32_t sample_rate = read_u32_le(fp);
    uint32_t byte_rate = read_u32_le(fp);
    uint16_t block_align = read_u16_le(fp);
    uint16_t bits_per_sample = read_u16_le(fp);

    (void)byte_rate;
    (void)block_align;

    if (subchunk1_size > 16) {
        fseek(fp, subchunk1_size - 16, SEEK_CUR);
    }

    if (audio_format != 1 || channels != 1 || bits_per_sample != 16) {
        fclose(fp);
        return NULL;
    }

    while (1) {
        char chunk_id[4];
        uint32_t chunk_len;
        if (fread(chunk_id, 1, 4, fp) != 4) {
            fclose(fp);
            return NULL;
        }
        chunk_len = read_u32_le(fp);
        if (memcmp(chunk_id, "data", 4) == 0) {
            uint32_t num_samples = chunk_len / 2;
            WavAudio *audio = (WavAudio *)calloc(1, sizeof(WavAudio));
            audio->sample_rate = sample_rate;
            audio->num_samples = num_samples;
            audio->samples = (int16_t *)malloc(num_samples * sizeof(int16_t));
            if (!audio->samples) {
                free(audio);
                fclose(fp);
                return NULL;
            }
            for (uint32_t i = 0; i < num_samples; ++i) {
                audio->samples[i] = read_i16_le(fp);
            }
            fclose(fp);
            return audio;
        }
        fseek(fp, chunk_len, SEEK_CUR);
    }
}

int wav_save(const char *path, const WavAudio *audio) {
    if (!audio || !audio->samples) {
        return 0;
    }

    FILE *fp = fopen(path, "wb");
    if (!fp) {
        return 0;
    }

    if (!fwrite("RIFF", 1, 4, fp) ||
        !write_u32_le(fp, 36 + audio->num_samples * 2) ||
        !fwrite("WAVE", 1, 4, fp) ||
        !fwrite("fmt ", 1, 4, fp) ||
        !write_u32_le(fp, 16) ||
        !write_u16_le(fp, 1) ||
        !write_u16_le(fp, 1) ||
        !write_u32_le(fp, audio->sample_rate) ||
        !write_u32_le(fp, audio->sample_rate * 2) ||
        !write_u16_le(fp, 2) ||
        !write_u16_le(fp, 16) ||
        !fwrite("data", 1, 4, fp) ||
        !write_u32_le(fp, audio->num_samples * 2)) {
        fclose(fp);
        return 0;
    }

    for (uint32_t i = 0; i < audio->num_samples; ++i) {
        if (!write_i16_le(fp, audio->samples[i])) {
            fclose(fp);
            return 0;
        }
    }

    fclose(fp);
    return 1;
}

void wav_free(WavAudio *audio) {
    if (!audio) {
        return;
    }
    free(audio->samples);
    free(audio);
}
