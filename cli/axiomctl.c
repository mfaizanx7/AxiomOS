#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/syscall.h>
#include <sys/utsname.h>
#include <limits.h>
#include <errno.h>

#include "../kernel/linux-6.12.1/include/uapi/linux/axiomos.h"

#define SYS_PROCINFO 463
#define SYS_GROUPINFO 464
#define SYS_PIDINFO 465

#define GREEN "\033[1;32m"
#define CYAN "\033[1;36m"
#define RED "\033[1;31m"
#define RESET "\033[0m"

static void banner(void)
{
    printf(CYAN);
    printf("========================================\n");
    printf("              AXIOM OS\n");
    printf("          Kernel Control Centre\n");
    printf("         Air University Islamabad\n");
    printf("========================================\n");
    printf(RESET);
}

static void system_info(void)
{
    struct axiom_groupinfo info = {0};

    if (syscall(SYS_GROUPINFO, &info) < 0) {
        perror("Group syscall");
        return;
    }

    printf("\n" GREEN "SYSTEM INFORMATION\n" RESET);

    printf("Operating System : %s\n", info.os_name);
    printf("Kernel Version   : %s\n", info.kernel_version);
    printf("Group ID         : %u\n", info.group_id);
    printf("RR Quantum       : %u ms\n",
           info.rr_timeslice_ms);
    printf("Memory Threshold : %u MB\n",
           info.memory_threshold_mb);
    printf("Device Buffer    : %u KB\n",
           info.device_buffer_kb);
}

static void print_process(struct axiom_procinfo *p)
{
    printf("\n" GREEN "PROCESS INFORMATION\n" RESET);

    printf("PID                  : %d\n", p->pid);
    printf("Parent PID           : %d\n", p->ppid);
    printf("UID                  : %u\n", p->uid);
    printf("Process Name         : %s\n", p->comm);
    printf("Nice Value           : %d\n", p->nice);
    printf("Scheduling Policy    : %u\n", p->policy);

    printf("Voluntary Switches   : %llu\n",
           (unsigned long long)p->voluntary_switches);

    printf("Involuntary Switches : %llu\n",
           (unsigned long long)p->involuntary_switches);
}

static void current_process(void)
{
    struct axiom_procinfo info = {0};

    if (syscall(SYS_PROCINFO, &info) < 0) {
        perror("Process syscall");
        return;
    }

    print_process(&info);
}

static void inspect_process(void)
{
    int pid;
    char input[64];

    struct axiom_procinfo info = {0};

    printf("Enter process PID: ");

    if (!fgets(input, sizeof(input), stdin))
        return;

    if (sscanf(input, "%d", &pid) != 1 || pid <= 0) {
        printf(RED "Invalid PID\n" RESET);
        return;
    }

    if (syscall(SYS_PIDINFO, pid, &info) < 0) {
        perror("PID syscall");
        return;
    }

    print_process(&info);
}

static void show_file(const char *path)
{
    FILE *file = fopen(path, "r");

    char buffer[4096];

    if (!file) {
        perror(path);
        return;
    }

    while (fgets(buffer, sizeof(buffer), file))
        printf("%s", buffer);

    fclose(file);
}


static void memory_inspector(void)
{
    char input[64];
    char command[256];
    char *end;
    long pid;

    printf("Enter process PID: ");

    if (!fgets(input, sizeof(input), stdin))
        return;

    errno = 0;
    pid = strtol(input, &end, 10);

    if (errno || end == input ||
        (*end != '\n' && *end != '\0') ||
        pid <= 0 || pid > INT_MAX) {

        printf(RED "Invalid PID\n" RESET);
        return;
    }

    snprintf(command, sizeof(command),
        "echo %ld | sudo tee /proc/memstat_g1 > /dev/null",
        pid);

    if (system(command) != 0) {
        printf(RED "Unable to select process\n" RESET);
        return;
    }

    if (system("sudo cat /proc/memstat_g1") != 0)
        printf(RED "Memory inspection failed\n" RESET);
}

static void menu(void)
{
    printf("\n" CYAN "MAIN MENU\n" RESET);

    printf("1. System Information\n");
    printf("2. Current Process Information\n");
    printf("3. Inspect Process by PID\n");
    printf("4. CPU Scheduler Monitor\n");
    printf("5. Memory Monitor\n");
    printf("6. Device Driver Statistics\n");
    printf("7. Interactive Device Console\n");
    printf("8. Scheduler Control Centre\n");
    printf("9. Performance Benchmark Centre\n");
    printf("10. System Diagnostics\n");
    printf("0. Exit\n");

    printf("\n" GREEN "axiom@kernel:~$ " RESET);
    fflush(stdout);
}

int main(void)
{
    char input[64];

    struct utsname kernel;

    if (uname(&kernel) < 0) {
        perror("uname");
        return 1;
    }

    if (strcmp(kernel.release,
               "6.12.1-final-G1-axiomos") != 0) {

        printf(RED "Compatible AxiomOS kernel required.\n"
               RESET);

        return 1;
    }

    banner();

    while (1) {

        menu();

        if (!fgets(input, sizeof(input), stdin))
            break;

        if (strcmp(input, "1\n") == 0)
            system_info();

        else if (strcmp(input, "2\n") == 0)
            current_process();

        else if (strcmp(input, "3\n") == 0)
            inspect_process();

        else if (strcmp(input, "4\n") == 0)
            show_file("/proc/schedinfo_g1");

        else if (strcmp(input, "5\n") == 0)
            memory_inspector();

        else if (strcmp(input, "6\n") == 0)
            show_file("/proc/driverstats_g1");

        else if (strcmp(input, "7\n") == 0) {
            if (system("sudo ./deviceconsole") != 0)
                printf("Device console failed.\n");
        }

        else if (strcmp(input, "8\n") == 0) {
            if (system("python3 schedulerconsole.py") != 0)
                printf("Scheduler console failed.\n");
        }

        else if (strcmp(input, "9\n") == 0) {
            if (system("python3 benchmarkconsole.py") != 0)
                printf("Benchmark console failed.\n");
        }

        else if (strcmp(input, "10\n") == 0) {
            if (system("python3 diagnostics.py") != 0)
                printf("Diagnostics reported an issue.\n");
        }

        else if (strcmp(input, "0\n") == 0)
            break;

        else
            printf(RED "Invalid option.\n" RESET);
    }

    printf(GREEN "\nAxiomOS session ended.\n" RESET);

    return 0;
}
