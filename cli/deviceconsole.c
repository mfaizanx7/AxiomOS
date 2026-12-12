#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/ioctl.h>

#define DEVICE "/dev/group1"
#define BUFFER_SIZE 2048

#define AXIOM_CLEAR _IO('A', 1)
#define AXIOM_GET_COUNT _IOR('A', 2, unsigned int)

#define GREEN "\033[1;32m"
#define CYAN "\033[1;36m"
#define RED "\033[1;31m"
#define RESET "\033[0m"

static void show_stats(void)
{
    FILE *fp = fopen("/proc/driverstats_g1", "r");
    char line[256];

    if (!fp) {
        perror("Driver statistics");
        return;
    }

    while (fgets(line, sizeof(line), fp))
        printf("%s", line);

    fclose(fp);
}

int main(void)
{
    int fd;
    char input[64];
    char buffer[BUFFER_SIZE + 2];
    unsigned int count;
    ssize_t result;

    fd = open(DEVICE, O_RDWR | O_NONBLOCK);

    if (fd < 0) {
        perror("Open device");
        return 1;
    }

    printf(CYAN);
    printf("\n====================================\n");
    printf("     AXIOM OS - DEVICE CONSOLE\n");
    printf("====================================\n");
    printf(RESET);

    printf("Device: %s\n", DEVICE);
    printf("Buffer capacity: %d bytes\n", BUFFER_SIZE);
    printf(GREEN "Device connected successfully\n" RESET);

    while (1) {

        printf("\n" CYAN "DEVICE CONTROL MENU\n" RESET);

        printf("1. Write data to kernel buffer\n");
        printf("2. Read data from kernel buffer\n");
        printf("3. Get byte count (IOCTL)\n");
        printf("4. Clear buffer (IOCTL)\n");
        printf("5. View driver statistics\n");
        printf("0. Return to main menu\n");

        printf(GREEN "\naxiom@device:~$ " RESET);
        fflush(stdout);

        if (!fgets(input, sizeof(input), stdin))
            break;

        if (strcmp(input, "1\n") == 0) {

            printf("Enter data: ");

            if (!fgets(buffer, sizeof(buffer), stdin))
                break;

            if (!strchr(buffer, '\n') && !feof(stdin)) {
                int ch;
                while ((ch = getchar()) != '\n' &&
                       ch != EOF) {}

                printf(RED "Input too long\n" RESET);
                continue;
            }

            buffer[strcspn(buffer, "\n")] = '\0';

            result = write(fd, buffer, strlen(buffer));

            if (result < 0)
                perror("Write failed");
            else {
                printf(GREEN
                       "[SUCCESS] %zd bytes written\n"
                       RESET, result);

                if ((size_t)result < strlen(buffer))
                    printf("Partial write: buffer full\n");
            }
        }

        else if (strcmp(input, "2\n") == 0) {

            result = read(fd, buffer, BUFFER_SIZE);

            if (result < 0) {

                if (errno == EAGAIN)
                    printf("Kernel buffer is empty.\n");
                else
                    perror("Read failed");

            } else {

                printf(GREEN
                       "[SUCCESS] %zd bytes received\n"
                       RESET, result);

                printf("Kernel data: ");
                fwrite(buffer, 1, result, stdout);
                printf("\n");
            }
        }

        else if (strcmp(input, "3\n") == 0) {

            if (ioctl(fd, AXIOM_GET_COUNT, &count) < 0)
                perror("IOCTL failed");
            else {
                printf("Buffer used: %u bytes\n", count);
                printf("Buffer capacity: %d bytes\n",
                       BUFFER_SIZE);

                if (count <= BUFFER_SIZE)
                    printf("Available space: %u bytes\n",
                           BUFFER_SIZE - count);
            }
        }

        else if (strcmp(input, "4\n") == 0) {

            if (ioctl(fd, AXIOM_CLEAR) < 0)
                perror("Clear failed");
            else
                printf(GREEN
                       "[SUCCESS] Kernel buffer cleared\n"
                       RESET);
        }

        else if (strcmp(input, "5\n") == 0) {

            show_stats();
        }

        else if (strcmp(input, "0\n") == 0) {

            break;
        }

        else {

            printf(RED "Invalid option\n" RESET);
        }
    }

    close(fd);

    printf(GREEN "\nDevice console closed.\n" RESET);

    return 0;
}
