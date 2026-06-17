#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "dsp.h"
#include "realtime.h"
#include "wav.h"

static void print_usage(const char *prog_name) {
    printf("Uso:\n");
    printf("  %s <entrada.wav> <saida.wav> <distortion|overdrive|fuzz|delay|bitcrusher>\n", prog_name);
    printf("  %s live <distortion|overdrive|fuzz|delay|bitcrusher>\n", prog_name);
}

int main(int argc, char **argv) {
    if (argc == 3 && strcmp(argv[1], "live") == 0) {
        const char *effect_name = argv[2];
        EffectType effect = dsp_effect_from_name(effect_name);
        if (effect < EFFECT_DISTORTION || effect > EFFECT_BITCRUSHER) {
            fprintf(stderr, "Erro: efeito '%s' não suportado.\n", effect_name);
            print_usage(argv[0]);
            return 2;
        }
        return realtime_run(effect_name);
    }

    if (argc != 4) {
        print_usage(argv[0]);
        return 1;
    }

    const char *input_path = argv[1];
    const char *output_path = argv[2];
    const char *effect_name = argv[3];

    EffectType effect = dsp_effect_from_name(effect_name);
    if (effect < EFFECT_DISTORTION || effect > EFFECT_BITCRUSHER) {
        fprintf(stderr, "Erro: efeito '%s' não suportado.\n", effect_name);
        print_usage(argv[0]);
        return 2;
    }

    WavAudio *audio = wav_load(input_path);
    if (audio == NULL) {
        fprintf(stderr, "Erro: não foi possível abrir '%s'.\n", input_path);
        return 3;
    }

    EffectParams params;
    memset(&params, 0, sizeof(params));
    params.type = effect;
    params.threshold = 0.75f;
    params.drive = 2.0f;
    params.mix = 0.50f;
    params.delay_samples = (uint32_t)(audio->sample_rate * 0.75f);
    params.bits = 8;

    if (dsp_apply_effect(audio, effect, &params) != 0) {
        fprintf(stderr, "Erro: falha ao processar o áudio.\n");
        wav_free(audio);
        return 4;
    }

    if (!wav_save(output_path, audio)) {
        fprintf(stderr, "Erro: não foi possível salvar '%s'.\n", output_path);
        wav_free(audio);
        return 5;
    }

    printf("Arquivo processado com sucesso: %s\n", output_path);
    wav_free(audio);
    return 0;
}
