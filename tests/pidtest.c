#define _GNU_SOURCE

#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <errno.h>
#include <limits.h>
#include <string.h>
#include <signal.h>
#include <sys/syscall.h>
#include <sys/wait.h>

#include "../kernel/linux-6.12.1/include/uapi/linux/axiomos.h"

#define SYS_AXIOM_GETPIDINFO 465

static int passed = 0;
static int failed = 0;

static void check(const char *name, int result)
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
    struct axiom_procinfo info = {0};

    long ret;

    printf("\n====================================\n");
    printf("   AXIOM OS - PID SYSCALL TEST\n");
    printf("====================================\n\n");

    ret = syscall(SYS_AXIOM_GETPIDINFO,
                  getpid(), &info);

    check("Retrieve own process information",
          ret == 0);

    check("Own PID accuracy",
          info.pid == getpid());

    check("Parent PID accuracy",
          info.ppid == getppid());

    check("UID accuracy",
          info.uid == getuid());

    printf("\n--- Process Information ---\n");

    printf("PID: %d\n", info.pid);
    printf("Parent PID: %d\n", info.ppid);
    printf("UID: %u\n", info.uid);
    printf("Process: %s\n", info.comm);
    printf("Nice: %d\n", info.nice);
    printf("Policy: %u\n", info.policy);

    printf("\n--- Child Process Test ---\n");

    fflush(stdout);

    pid_t child = fork();

    if (child == 0) {
        sleep(10);
        _exit(0);
    }

    if (child > 0) {

        memset(&info, 0, sizeof(info));

        ret = syscall(SYS_AXIOM_GETPIDINFO,
                      child, &info);

        check("Retrieve child process information",
              ret == 0);

        check("Child PID accuracy",
              info.pid == child);

        check("Child parent PID accuracy",
              info.ppid == getpid());

        kill(child, SIGTERM);
        waitpid(child, NULL, 0);

    } else {
        check("Create child process", 0);
    }

    printf("\n--- Error Handling ---\n");

    errno = 0;

    ret = syscall(SYS_AXIOM_GETPIDINFO,
                  0, &info);

    check("Zero PID returns EINVAL",
          ret == -1 && errno == EINVAL);

    errno = 0;

    ret = syscall(SYS_AXIOM_GETPIDINFO,
                  -1, &info);

    check("Negative PID returns EINVAL",
          ret == -1 && errno == EINVAL);

    errno = 0;

    ret = syscall(SYS_AXIOM_GETPIDINFO,
                  INT_MAX, &info);

    check("Nonexistent PID returns ESRCH",
          ret == -1 && errno == ESRCH);

    errno = 0;

    ret = syscall(SYS_AXIOM_GETPIDINFO,
                  getpid(), NULL);

    check("NULL pointer returns EINVAL",
          ret == -1 && errno == EINVAL);

    errno = 0;

    ret = syscall(SYS_AXIOM_GETPIDINFO,
                  getpid(), (void *)1);

    check("Invalid address returns EFAULT",
          ret == -1 && errno == EFAULT);

    printf("\n====================================\n");
    printf("Total Tests: %d\n", passed + failed);
    printf("Passed: %d\n", passed);
    printf("Failed: %d\n", failed);
    printf("====================================\n");

    return failed ? 1 : 0;
}
