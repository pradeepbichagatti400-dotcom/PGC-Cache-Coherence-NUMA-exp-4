#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <omp.h>

int main(int argc, char **argv) {

    /* Get memory size in MB (default: 512 MB) */
    size_t mb = argc > 1 ? atol(argv[1]) : 512;

    size_t n = mb << 20;

    /* Allocate memory buffer */
    char *buf = malloc(n);

    if (buf == NULL) {
        perror("Memory allocation failed");
        return 1;
    }

    /* First touch: pages are placed by the NUMA policy */
    memset(buf, 1, n);

    long sum = 0;

    double t0 = omp_get_wtime();

    /* Perform four memory access passes */
    for (int pass = 0; pass < 4; pass++) {

        #pragma omp parallel for reduction(+:sum)

        for (size_t i = 0; i < n; i += 64) {
            /* Read one byte per 64-byte cache line */
            sum += buf[i];
        }
    }

    double elapsed = omp_get_wtime() - t0;

    printf("buffer=%zu MB | threads=%d | sum=%ld | time=%.4f s\n",
           mb, omp_get_max_threads(), sum, elapsed);

    free(buf);

    return 0;
}