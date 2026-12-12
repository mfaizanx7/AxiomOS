#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>
#include <errno.h>
#include <sys/ioctl.h>
#include <sys/wait.h>
#include <poll.h>

#define DEVICE "/dev/group1"
#define BUFFER_SIZE 2048

#define AXIOM_CLEAR _IO('A', 1)
#define AXIOM_GET_COUNT _IOR('A', 2, unsigned int)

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

static int get_count(int fd)
{
    unsigned int count = 0;

    if (ioctl(fd, AXIOM_GET_COUNT, &count) < 0)
        return -1;

    return (int)count;
}

static int wait_success(pid_t pid)
{
    int status;

    if (pid <= 0)
        return 0;

    if (waitpid(pid, &status, 0) < 0)
        return 0;

    return WIFEXITED(status) &&
           WEXITSTATUS(status) == 0;
}

int main(void)
{
    int fd;
    ssize_t ret;

    char buffer[BUFFER_SIZE + 1];
    char full_buffer[BUFFER_SIZE];

    const char *message = "Hello from AxiomOS";

    printf("\n====================================\n");
    printf("   AXIOM OS - DEVICE DRIVER TEST\n");
    printf("====================================\n\n");

    fd = open(DEVICE, O_RDWR | O_NONBLOCK);

    if (fd < 0) {
        perror("Device open failed");
        return 1;
    }

    check("Open character device", fd >= 0);

    check("IOCTL clear buffer",
          ioctl(fd, AXIOM_CLEAR) == 0);

    check("Initial byte count is zero",
          get_count(fd) == 0);

    ret = write(fd, message, strlen(message));

    check("Write message to kernel buffer",
          ret == (ssize_t)strlen(message));

    check("IOCTL reports correct byte count",
          get_count(fd) == (int)strlen(message));

    memset(buffer, 0, sizeof(buffer));

    ret = read(fd, buffer, sizeof(buffer) - 1);

    check("Read message from kernel buffer",
          ret == (ssize_t)strlen(message));

    check("Read/write data integrity",
          strcmp(buffer, message) == 0);

    check("Buffer empty after reading",
          get_count(fd) == 0);

    errno = 0;
    ret = read(fd, buffer, sizeof(buffer));

    check("Non-blocking empty read returns EAGAIN",
          ret == -1 && errno == EAGAIN);

    memset(full_buffer, 'X', sizeof(full_buffer));

    ret = write(fd, full_buffer, sizeof(full_buffer));

    check("Full 2048-byte buffer capacity",
          ret == BUFFER_SIZE);

    check("Full buffer byte count",
          get_count(fd) == BUFFER_SIZE);

    errno = 0;
    ret = write(fd, "Y", 1);

    check("Full buffer returns ENOSPC",
          ret == -1 && errno == ENOSPC);

    check("Clear full buffer",
          ioctl(fd, AXIOM_CLEAR) == 0 &&
          get_count(fd) == 0);

    errno = 0;
    ret = ioctl(fd, _IO('A', 99));

    check("Invalid IOCTL returns ENOTTY",
          ret == -1 && errno == ENOTTY);

    printf("\n--- Concurrent Writer Test ---\n");

    fflush(stdout);

    pid_t writers[2];

    for (int i = 0; i < 2; i++) {

        writers[i] = fork();

        if (writers[i] == 0) {

            char data[512];

            memset(data, i == 0 ? 'A' : 'B',
                   sizeof(data));

            int writer_fd = open(DEVICE, O_WRONLY);

            if (writer_fd < 0)
                _exit(1);

            ssize_t written = write(
                writer_fd, data, sizeof(data));

            close(writer_fd);

            _exit(written == sizeof(data) ? 0 : 1);
        }
    }

    int writer1_ok = wait_success(writers[0]);
    int writer2_ok = wait_success(writers[1]);

    check("Concurrent writer 1", writer1_ok);
    check("Concurrent writer 2", writer2_ok);

    check("Concurrent byte count equals 1024",
          get_count(fd) == 1024);

    ret = read(fd, buffer, sizeof(buffer));

    int count_a = 0;
    int count_b = 0;

    for (ssize_t i = 0; i < ret; i++) {

        if (buffer[i] == 'A')
            count_a++;

        if (buffer[i] == 'B')
            count_b++;
    }

    check("Concurrent data integrity",
          ret == 1024 &&
          count_a == 512 &&
          count_b == 512);

    printf("\n--- Blocking Read Test ---\n");

    ioctl(fd, AXIOM_CLEAR);

    fflush(stdout);

    pid_t reader = fork();

    if (reader == 0) {

        char data[32] = {0};

        alarm(5);

        int reader_fd = open(DEVICE, O_RDONLY);

        if (reader_fd < 0)
            _exit(1);

        ssize_t bytes = read(
            reader_fd, data, sizeof(data));

        close(reader_fd);

        _exit(bytes == 6 &&
              memcmp(data, "WAKEUP", 6) == 0
              ? 0 : 1);
    }

    int status;
    pid_t early = -1;

    if (reader > 0) {
        sleep(1);
        early = waitpid(reader, &status, WNOHANG);
    }

    check("Reader waits while buffer is empty",
          reader > 0 && early == 0);

    ret = write(fd, "WAKEUP", 6);

    check("Write wakes blocked reader", ret == 6);

    int reader_ok = 0;

    if (reader > 0 && early == 0)
        reader_ok = wait_success(reader);

    check("Blocking reader receives correct data",
          reader_ok);

    check("Final buffer is empty",
          get_count(fd) == 0);

    check("Close character device",
          close(fd) == 0);

    printf("\n====================================\n");
    printf("Total Tests: %d\n", passed + failed);
    printf("Passed: %d\n", passed);
    printf("Failed: %d\n", failed);
    printf("====================================\n");

    return failed ? 1 : 0;
}
