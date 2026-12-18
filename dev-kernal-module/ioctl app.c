#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>

#define SENSOR_MAGIC 'S'

#define SENSOR_RESET   _IO(SENSOR_MAGIC, 1)
#define SENSOR_ENABLE  _IO(SENSOR_MAGIC, 2)
#define SENSOR_DISABLE _IO(SENSOR_MAGIC, 3)

int main(void)
{
    int fd;

    fd = open("/dev/embedded_sensor", O_RDWR);

    if (fd < 0)
    {
        perror("open failed");
        return 1;
    }

    ioctl(fd, SENSOR_ENABLE);

    sleep(2);

    ioctl(fd, SENSOR_DISABLE);

    ioctl(fd, SENSOR_RESET);

    close(fd);

    return 0;
}
