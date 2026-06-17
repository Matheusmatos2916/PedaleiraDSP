#include <stdio.h>
#include <stdint.h>

#include "distortion.h"

int test_distortion_run(void) {
    int16_t samples[4] = { 20000, -20000, 30000, -30000 };
    distortion_apply(samples, 4, 0.5f);

    if (samples[0] > 16383 || samples[1] < -16383) {
        fprintf(stderr, "Falha no teste de distortion\n");
        return 1;
    }

    printf("Teste distortion OK\n");
    return 0;
}
