
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>

int main(void)
{
    int fd;

    printf("Opening sensor device...\n");

    fd = open("/dev/embedded_sensor", O_RDWR);

    if (fd < 0) {
        perror("Device open failed");
        return 1;
    }

    printf("Device opened successfully. FD = %d\n", fd);

    sleep(3);

    printf("Closing sensor device...\n");

    close(fd);

    printf("Application finished.\n");

    return 0;
}
