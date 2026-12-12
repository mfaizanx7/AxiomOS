#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sched.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <time.h>
#include <stdint.h>

#define DURATION 3
#define WORKERS 3

static double get_time(clockid_t clock_id)
{
    struct timespec ts;

    clock_gettime(clock_id, &ts);

    return ts.tv_sec + ts.tv_nsec / 1e9;
}

static void worker(int id, int policy, int priority,
                   int nice_value, double start)
{
    struct sched_param param = {
        .sched_priority = priority
    };

    volatile uint64_t counter = 0;
    double cpu_start, cpu_used;

    if (setpriority(PRIO_PROCESS, 0, nice_value) == -1) {
        perror("setpriority");
        _exit(1);
    }

    if (sched_setscheduler(0, policy, &param) == -1) {
        perror("sched_setscheduler");
        _exit(1);
    }

    while (get_time(CLOCK_MONOTONIC) < start)
        usleep(1000);

    cpu_start = get_time(CLOCK_PROCESS_CPUTIME_ID);

    while (get_time(CLOCK_MONOTONIC) < start + DURATION) {
        for (int i = 0; i < 10000; i++)
            counter++;
    }

    cpu_used = get_time(CLOCK_PROCESS_CPUTIME_ID)
               - cpu_start;

    printf("%-8d %-8d %-8d %-8d %-12.4f %-10.2f %llu\n",
           id,
           getpid(),
           nice_value,
           priority,
           cpu_used,
           cpu_used / DURATION * 100.0,
           (unsigned long long)counter);

    fflush(stdout);

    _exit(0);
}

static int run_test(int policy, int equal_priority)
{
    pid_t children[WORKERS];
    int nice_values[] = {-5, 0, 10};
    int priorities[] = {10, 20, 30};

    double start = get_time(CLOCK_MONOTONIC) + 1.0;
    int created = 0;
    int failed = 0;

    printf("\n========================================\n");

    printf("Policy: %s\n",
           policy == SCHED_RR ? (equal_priority ? "RR - EQUAL PRIORITY" : "RR - DIFFERENT PRIORITIES") : "NORMAL");

    printf("Duration: %d seconds\n", DURATION);

    printf("========================================\n");

    printf("%-8s %-8s %-8s %-8s %-12s %-10s %s\n",
           "Worker", "PID", "Nice", "RT-Prio",
           "CPU-Time(s)", "CPU-%", "Iterations");

    fflush(stdout);

    for (int i = 0; i < WORKERS; i++) {

        children[i] = fork();

        if (children[i] == 0) {

            worker(
                i + 1,
                policy,
                policy == SCHED_RR ? (equal_priority ? 20 : priorities[i]) : 0,
                policy == SCHED_RR ? 0 : nice_values[i],
                start
            );
        }

        if (children[i] < 0) {
            perror("fork");
            failed = 1;
            break;
        }

        created++;
    }

    for (int i = 0; i < created; i++) {
        int status;

        if (waitpid(children[i], &status, 0) < 0 ||
            !WIFEXITED(status) ||
            WEXITSTATUS(status) != 0)
            failed = 1;
    }

    return failed;
}

int main(void)
{
    cpu_set_t allowed, selected;
    int cpu = -1;

    if (geteuid() != 0) {
        fprintf(stderr, "Run using sudo ./schedtest\n");
        return 1;
    }

    if (sched_getaffinity(0, sizeof(allowed),
                          &allowed) == -1) {
        perror("sched_getaffinity");
        return 1;
    }

    for (int i = 0; i < CPU_SETSIZE; i++) {
        if (CPU_ISSET(i, &allowed)) {
            cpu = i;
            break;
        }
    }

    if (cpu < 0)
        return 1;

    CPU_ZERO(&selected);
    CPU_SET(cpu, &selected);

    if (sched_setaffinity(0, sizeof(selected),
                          &selected) == -1) {
        perror("sched_setaffinity");
        return 1;
    }

    printf("\nAXIOM OS - CPU SCHEDULING BENCHMARK\n");
    printf("All workers pinned to CPU %d\n", cpu);

    if (run_test(SCHED_OTHER, 0))
        return 1;

    if (run_test(SCHED_RR, 0))
        return 1;

    if (run_test(SCHED_RR, 1))
        return 1;

    printf("\nBenchmark completed successfully.\n");

    return 0;
}
