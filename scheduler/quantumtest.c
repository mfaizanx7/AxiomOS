#define _GNU_SOURCE

#include <stdio.h>
#include <sched.h>
#include <time.h>

int main(void)
{
    struct sched_param param = {
        .sched_priority = 20
    };

    struct timespec interval;

    if (sched_setscheduler(0, SCHED_RR, &param) < 0) {
        perror("sched_setscheduler");
        return 1;
    }

    if (sched_rr_get_interval(0, &interval) < 0) {
        perror("sched_rr_get_interval");
        return 1;
    }

    double ms = interval.tv_sec * 1000.0
              + interval.tv_nsec / 1000000.0;

    printf("AXIOM OS - RR QUANTUM TEST\n\n");
    printf("Scheduling policy: SCHED_RR\n");
    printf("Priority: 20\n");
    printf("Expected quantum: 100 ms\n");
    printf("Actual quantum: %.2f ms\n", ms);

    if (ms == 100.0) {
        printf("[PASS] Correct RR quantum\n");
        return 0;
    }

    printf("[FAIL] Unexpected RR quantum\n");
    return 1;
}
