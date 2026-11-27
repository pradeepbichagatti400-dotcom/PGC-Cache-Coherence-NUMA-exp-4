
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <omp.h>

#define N 100000000L
#define MB 512UL

/* Run the false-sharing counter test */
double run_counters(int nt, int stride, long *total)
{
    size_t bytes = ((size_t)nt * stride * sizeof(long) + 63) / 64 * 64;

    long *cnt = aligned_alloc(64, bytes);

    if (cnt == NULL) {
        perror("Memory allocation failed");
        exit(EXIT_FAILURE);
    }

    memset(cnt, 0, bytes);

    omp_set_num_threads(nt);

    double t0 = omp_get_wtime();

    #pragma omp parallel
    {
        volatile long *p =
            &cnt[omp_get_thread_num() * stride];

        for (long i = 0; i < N / nt; i++) {
            (*p)++;
        }
    }

    double elapsed = omp_get_wtime() - t0;

    *total = 0;

    for (int i = 0; i < nt; i++) {
        *total += cnt[i * stride];
    }

    free(cnt);

    return elapsed;
}

/* Run the memory bandwidth sweep */
double run_sweep(char *buf, size_t n, int nt)
{
    long sum = 0;

    omp_set_num_threads(nt);

    double t0 = omp_get_wtime();

    for (int pass = 0; pass < 4; pass++) {
        #pragma omp parallel for reduction(+:sum)
        for (size_t i = 0; i < n; i += 64) {
            sum += buf[i];
        }
    }

    double elapsed = omp_get_wtime() - t0;

    printf("Threads=%d | Checksum=%ld | Time=%.4f s\n",
           nt, sum, elapsed);

    return elapsed;
}

int main(void)
{
    int thread_counts[] = {1, 2, 4};
    int count = sizeof(thread_counts) / sizeof(thread_counts[0]);

    long total;
    double elapsed;

    printf("========================================\n");
    printf(" FALSE SHARING COMPARISON\n");
    printf("========================================\n");

    printf("Threads | Layout   | Correct | Time (s)\n");
    printf("----------------------------------------\n");

    for (int i = 0; i < count; i++) {
        int nt = thread_counts[i];

        /* Adjacent counters */
        elapsed = run_counters(nt, 1, &total);

        printf("%7d | adjacent | %s | %.4f\n",
               nt, total == N ? "YES" : "NO", elapsed);

        /* Padded counters */
        elapsed = run_counters(nt, 8, &total);

        printf("%7d | padded   | %s | %.4f\n",
               nt, total == N ? "YES" : "NO", elapsed);
    }

    printf("\n========================================\n");
    printf(" NUMA MEMORY ACCESS COMPARISON\n");
    printf("========================================\n");

    size_t n = MB * 1024UL * 1024UL;

    printf("Allocating %lu MB memory...\n", MB);

    char *buf = malloc(n);

    if (buf == NULL) {
        perror("Memory allocation failed");
        return EXIT_FAILURE;
    }

    memset(buf, 1, n);

    printf("\nMemory sweep results:\n");

    run_sweep(buf, n, 1);
    run_sweep(buf, n, 2);

    free(buf);

    printf("\nExperiment completed successfully.\n");

    return 0;
}
