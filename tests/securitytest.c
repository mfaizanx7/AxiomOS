#define _GNU_SOURCE

#include <stdio.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <sys/syscall.h>

#include "../kernel/linux-6.12.1/include/uapi/linux/axiomos.h"

#define SYS_AXIOM_GETPIDINFO 465

int main(void)
{
    struct axiom_procinfo info = {0};

    printf("AXIOM OS - SECURITY VALIDATION\n\n");

    if (geteuid() == 0) {
        printf("Run as a normal user, not root.\n");
        return 1;
    }

    printf("Current UID: %d\n", getuid());

    errno = 0;

    long ret = syscall(
        SYS_AXIOM_GETPIDINFO, 1, &info
    );

    if (ret == -1 && errno == EACCES) {

        printf("[PASS] Unauthorized access denied\n");
        printf("Target PID: 1\n");
        printf("Error: %s\n", strerror(errno));

        return 0;
    }

    printf("[FAIL] Expected access denial\n");
    printf("Return value: %ld\n", ret);
    printf("Error: %s\n", strerror(errno));

    return 1;
}
