#define _GNU_SOURCE
#include <stdio.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>

#include "../kernel/linux-6.12.1/include/uapi/linux/axiomos.h"

#define AXIOM_GETPROCINFO 463
#define AXIOM_GETGROUPINFO 464

int main(void)
{
    struct axiom_procinfo p = {0};
    struct axiom_groupinfo g = {0};

    printf("\n================================\n");
    printf("     AXIOM OS SYSTEM TEST\n");
    printf("================================\n");

    if (syscall(AXIOM_GETPROCINFO, &p) == -1) {
        perror("Process syscall failed");
        return 1;
    }

    printf("\n[1] PROCESS INFORMATION\n");
    printf("PID: %d\n", p.pid);
    printf("Parent PID: %d\n", p.ppid);
    printf("User ID: %u\n", p.uid);
    printf("Nice Value: %d\n", p.nice);
    printf("Scheduling Policy: %u\n", p.policy);
    printf("Process Name: %s\n", p.comm);

    printf("Voluntary Switches: %llu\n",
           (unsigned long long)p.voluntary_switches);

    printf("Involuntary Switches: %llu\n",
           (unsigned long long)p.involuntary_switches);

    if (syscall(AXIOM_GETGROUPINFO, &g) == -1) {
        perror("Group syscall failed");
        return 1;
    }

    printf("\n[2] GROUP INFORMATION\n");
    printf("OS Name: %s\n", g.os_name);
    printf("Kernel Version: %s\n", g.kernel_version);
    printf("Group ID: %u\n", g.group_id);
    printf("RR Timeslice: %u ms\n", g.rr_timeslice_ms);
    printf("Memory Threshold: %u MB\n",
           g.memory_threshold_mb);
    printf("Device Buffer: %u KB\n", g.device_buffer_kb);

    printf("\nBoth system calls returned successfully!\n");

    return 0;
}
