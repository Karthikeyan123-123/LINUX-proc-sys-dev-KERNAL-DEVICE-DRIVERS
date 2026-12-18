
#include <linux/init.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/uaccess.h>
#include <linux/version.h>
#include <linux/errno.h>
#include <linux/ioctl.h>
#define BUFFER_SIZE 128
#define SENSOR_MAGIC 'S'

#define SENSOR_RESET   _IO(SENSOR_MAGIC, 1)
#define SENSOR_ENABLE  _IO(SENSOR_MAGIC, 2)
#define SENSOR_DISABLE _IO(SENSOR_MAGIC, 3)
static dev_t dev_num;
static long sensor_ioctl(struct file *file,
                         unsigned int cmd,
                         unsigned long arg)
static struct cdev sensor_cdev;
static struct class *sensor_class;
static struct device *sensor_device;

/* Kernel-side storage */
static char sensor_buffer[BUFFER_SIZE] =
    "Embedded sensor ready\n";

static size_t data_size =
    sizeof("Embedded sensor ready\n") - 1;


/* Called when userspace opens the device */
static int sensor_open(struct inode *inode,
                       struct file *file)
{
    pr_info("embedded_sensor: Device opened\n");

    return 0;
}


/* Called when userspace reads from the device */
static ssize_t sensor_read(struct file *file,
                           char __user *user_buffer,
                           size_t count,
                           loff_t *offset)
{
    size_t available;
    size_t bytes_to_copy;
    unsigned long not_copied;
    size_t bytes_copied;

    pr_info("embedded_sensor: Read requested\n");

    /* Check whether the reader reached the end */
    if (*offset >= data_size)
        return 0;

    /* Calculate how many valid bytes remain */
    available = data_size - *offset;

    /* Do not copy more than requested or available */
    bytes_to_copy = min(count, available);

    /* Copy data from kernel memory to userspace */
    not_copied = copy_to_user(
        user_buffer,
        sensor_buffer + *offset,
        bytes_to_copy
    );

    /* Calculate the number of bytes actually copied */
    bytes_copied = bytes_to_copy - not_copied;

    if (bytes_copied == 0 && not_copied != 0)
        return -EFAULT;

    /* Advance the file position */
    *offset += bytes_copied;

    pr_info("embedded_sensor: Read %zu bytes\n",
            bytes_copied);

    return bytes_copied;
}


/* Called when userspace writes to the device */
static ssize_t sensor_write(struct file *file,
                            const char __user *user_buffer,
                            size_t count,
                            loff_t *offset)
{
    size_t space;
    size_t bytes_to_copy;
    unsigned long not_copied;
    size_t bytes_copied;

    pr_info("embedded_sensor: Write requested\n");

    /* Check whether the write starts beyond the buffer */
    if (*offset >= BUFFER_SIZE)
        return -ENOSPC;

    /* Calculate free space */
    space = BUFFER_SIZE - *offset;

    /* Limit the write to the available space */
    bytes_to_copy = min(count, space);

    /* Copy data from userspace to kernel memory */
    not_copied = copy_from_user(
        sensor_buffer + *offset,
        user_buffer,
        bytes_to_copy
    );

    /* Calculate the number of bytes actually copied */
    bytes_copied = bytes_to_copy - not_copied;

    if (bytes_copied == 0 && not_copied != 0)
        return -EFAULT;

    /* Advance the file position */
    *offset += bytes_copied;

    /* Update the number of valid bytes */
    if (*offset > data_size)
        data_size = *offset;

    pr_info("embedded_sensor: Wrote %zu bytes\n",
            bytes_copied);

    return bytes_copied;
}


/* Called when the open-file instance is released */
static int sensor_release(struct inode *inode,
                          struct file *file)
{
    pr_info("embedded_sensor: Device closed\n");

    return 0;
}


/* Register our device operations */
static const struct file_operations sensor_fops = {
    .owner   = THIS_MODULE,
    .open    = sensor_open,
    .read    = sensor_read,
    .write   = sensor_write,
    .release = sensor_release,
 .unlocked_ioctl   = sensor_ioctl,
};


static int __init embedded_sensor_init(void)
{
    int ret;

    pr_info("embedded_sensor: Initializing\n");

    ret = alloc_chrdev_region(
        &dev_num, 0, 1, "embedded_sensor"
    );

    if (ret < 0)
        return ret;

    cdev_init(&sensor_cdev, &sensor_fops);
    sensor_cdev.owner = THIS_MODULE;

    ret = cdev_add(&sensor_cdev, dev_num, 1);

    if (ret < 0)
        goto error_unregister;

#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 4, 0)
    sensor_class = class_create("embedded_sensor");
#else
    sensor_class = class_create(THIS_MODULE, "embedded_sensor");
#endif

    if (IS_ERR(sensor_class)) {
        ret = PTR_ERR(sensor_class);
        goto error_cdev;
    }

    sensor_device = device_create(
        sensor_class,
        NULL,
        dev_num,
        NULL,
        "embedded_sensor"
    );

    if (IS_ERR(sensor_device)) {
        ret = PTR_ERR(sensor_device);
        goto error_class;
    }

    pr_info("embedded_sensor: Driver registered\n");
    pr_info("Major = %u, Minor = %u\n",
            MAJOR(dev_num), MINOR(dev_num));

    return 0;


error_class:
    class_destroy(sensor_class);

error_cdev:
    cdev_del(&sensor_cdev);

error_unregister:
    unregister_chrdev_region(dev_num, 1);

    return ret;
}

static long sensor_ioctl(struct file *file,
                         unsigned int cmd,
                         unsigned long arg)
{
    switch (cmd)
    {
        case SENSOR_RESET:

            data_size = 0;
            memset(sensor_buffer, 0, sizeof(sensor_buffer));

            pr_info("Sensor reset\n");

            break;

        case SENSOR_ENABLE:

            sensor_enabled = 1;

            pr_info("Sensor enabled\n");

            break;

        case SENSOR_DISABLE:

            sensor_enabled = 0;

            pr_info("Sensor disabled\n");

            break;

        default:

            return -ENOTTY;
    }

    return 0;
}


static void __exit embedded_sensor_exit(void)
{
    device_destroy(sensor_class, dev_num);

    class_destroy(sensor_class);

    cdev_del(&sensor_cdev);

    unregister_chrdev_region(dev_num, 1);

    pr_info("embedded_sensor: Driver removed\n");
}


module_init(embedded_sensor_init);
module_exit(embedded_sensor_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Karthi");
MODULE_DESCRIPTION("Character device with read and write operations");
