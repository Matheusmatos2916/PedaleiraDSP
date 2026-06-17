#include <stdio.h>

int test_distortion_run(void);
int test_delay_run(void);
int test_bitcrusher_run(void);

int main(void) {
    int status = 0;
    status |= test_distortion_run();
    status |= test_delay_run();
    status |= test_bitcrusher_run();
    if (status != 0) {
        fprintf(stderr, "Um ou mais testes falharam.\n");
        return 1;
    }
    printf("Todos os testes passaram.\n");
    return 0;
}
