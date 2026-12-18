
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>

int main(void)
{
    int fd;
    ssize_t bytes;
    char buffer[129];

    const char message[] = "Temperature: 35 degrees C\n";

    /* Open device for writing */
    fd = open("/dev/embedded_sensor", O_WRONLY);

    if (fd < 0) {
        perror("Device open for writing failed");
        return 1;
    }

    printf("Sending data to kernel...\n");

    bytes = write(fd, message, sizeof(message) - 1);

    if (bytes < 0) {
        perror("write failed");
        close(fd);
        return 1;
    }

    printf("Bytes written: %zd\n", bytes);

    close(fd);

    /* Open device again for reading */
    fd = open("/dev/embedded_sensor", O_RDONLY);

    if (fd < 0) {
        perror("Device open for reading failed");
        return 1;
    }

    printf("\nReading data from kernel...\n");

    bytes = read(fd, buffer, sizeof(buffer) - 1);

    if (bytes < 0) {
        perror("read failed");
        close(fd);
        return 1;
    }

    buffer[bytes] = '\0';

    printf("Bytes received: %zd\n", bytes);
    printf("Kernel data: %s", buffer);

    close(fd);

    return 0;
}
