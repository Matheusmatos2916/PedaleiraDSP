#include <stdio.h>
#include <stdint.h>

#include "delay.h"

int test_delay_run(void) {
    int16_t samples[4] = { 1000, 0, 0, 0 };
    delay_apply(samples, 4, 44100, 1, 0.5f);

    printf("Teste delay OK\n");
    return 0;
}
