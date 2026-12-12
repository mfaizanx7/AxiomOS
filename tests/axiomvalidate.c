#define _GNU_SOURCE
#include <stdio.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>

#include "../kernel/linux-6.12.1/include/uapi/linux/axiomos.h"

#define PROC_INFO 463
#define GROUP_INFO 464

int passed = 0;
int failed = 0;

void check(const char *name, int result)
{
    printf("[%s] %s\n",
           result ? "PASS" : "FAIL", name);

    if (result)
        passed++;
    else
        failed++;
}

int main(void)
{
    struct axiom_procinfo p = {0};
    struct axiom_groupinfo g = {0};
    long ret;

    printf("\nAXIOM OS - VALIDATION SUITE\n\n");

    ret = syscall(PROC_INFO, &p);

    check("Process syscall", ret == 0);
    check("PID accuracy", p.pid == getpid());
    check("Parent PID accuracy", p.ppid == getppid());
    check("UID accuracy", p.uid == getuid());

    ret = syscall(GROUP_INFO, &g);

    check("Group syscall", ret == 0);
    check("OS name", strcmp(g.os_name, "AxiomOS") == 0);
    check("Group ID", g.group_id == 1);
    check("RR timeslice", g.rr_timeslice_ms == 100);
    check("Memory threshold", g.memory_threshold_mb == 72);
    check("Device buffer", g.device_buffer_kb == 2);

    errno = 0;
    ret = syscall(PROC_INFO, NULL);
    check("Process NULL pointer",
          ret == -1 && errno == EINVAL);

    errno = 0;
    ret = syscall(PROC_INFO, (void *)1);
    check("Process invalid address",
          ret == -1 && errno == EFAULT);

    errno = 0;
    ret = syscall(GROUP_INFO, NULL);
    check("Group NULL pointer",
          ret == -1 && errno == EINVAL);

    errno = 0;
    ret = syscall(GROUP_INFO, (void *)1);
    check("Group invalid address",
          ret == -1 && errno == EFAULT);

    printf("\n============================\n");
    printf("Total Tests: %d\n", passed + failed);
    printf("Passed: %d\n", passed);
    printf("Failed: %d\n", failed);
    printf("============================\n");

    return failed ? 1 : 0;
}
