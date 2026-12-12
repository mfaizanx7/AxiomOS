#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/resource.h>
#include <string.h>

#define MB (1024UL * 1024UL)
#define STEP_MB 16
#define MAX_MB 128
#define STEPS (MAX_MB / STEP_MB)

int main(void)
{
    void *blocks[STEPS] = {0};

    long page_size = sysconf(_SC_PAGESIZE);

    struct rusage usage;

    int allocated = 0;

    if (page_size <= 0)
        return 1;

    printf("\n====================================\n");
    printf("   AXIOM OS - MEMORY STRESS TEST\n");
    printf("====================================\n");

    printf("Process PID: %d\n", getpid());
    printf("Page size: %ld bytes\n", page_size);
    printf("Memory threshold: 72 MB\n");
    printf("Maximum allocation: 128 MB\n\n");

    printf("Starting in 5 seconds...\n");
    fflush(stdout);

    sleep(5);

    for (int i = 0; i < STEPS; i++) {

        blocks[i] = mmap(
            NULL,
            STEP_MB * MB,
            PROT_READ | PROT_WRITE,
            MAP_PRIVATE | MAP_ANONYMOUS,
            -1,
            0
        );

        if (blocks[i] == MAP_FAILED) {
            perror("mmap");
            break;
        }

        allocated++;

        volatile unsigned char *ptr = blocks[i];

        for (size_t j = 0;
             j < STEP_MB * MB;
             j += page_size) {

            ptr[j] = 1;
        }

        getrusage(RUSAGE_SELF, &usage);

        printf("\n[STEP %d]\n", i + 1);

        printf("Allocated Memory: %d MB\n",
               (i + 1) * STEP_MB);

        printf("Peak RSS: %.2f MB\n",
               usage.ru_maxrss / 1024.0);

        printf("Minor Page Faults: %ld\n",
               usage.ru_minflt);

        printf("Major Page Faults: %ld\n",
               usage.ru_majflt);

        if (usage.ru_maxrss > 72 * 1024)
            printf("STATUS: THRESHOLD EXCEEDED\n");
        else
            printf("STATUS: NORMAL\n");

        fflush(stdout);

        sleep(3);
    }

    printf("\nHolding allocated memory for 15 seconds...\n");
    fflush(stdout);

    sleep(15);

    for (int i = 0; i < allocated; i++) {

        munmap(blocks[i], STEP_MB * MB);
    }

    printf("\nAll allocated blocks released.\n");

    if (allocated != STEPS) {
        printf("Memory test incomplete.\n");
        return 1;
    }

    printf("Memory test completed successfully.\n");

    return 0;
}
