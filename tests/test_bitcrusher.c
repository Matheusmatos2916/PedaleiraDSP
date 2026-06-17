#include <stdio.h>
#include <stdint.h>

#include "bitcrusher.h"

int test_bitcrusher_run(void) {
    int16_t samples[4] = { 12000, -12000, 0, 32767 };
    bitcrusher_apply(samples, 4, 4);

    if (samples[0] == 12000 && samples[1] == -12000) {
        fprintf(stderr, "Falha no teste de bitcrusher\n");
        return 1;
    }

    printf("Teste bitcrusher OK\n");
    return 0;
}
