
#include <linux/init.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/version.h>

static dev_t dev_num;

static struct cdev sensor_cdev;
static struct class *sensor_class;
static struct device *sensor_device;

/* Called when userspace opens /dev/embedded_sensor */
static int sensor_open(struct inode *inode,
                       struct file *file)
{
    pr_info("embedded_sensor: Device opened\n");

    pr_info("Major = %u, Minor = %u\n",
            imajor(inode), iminor(inode));

    return 0;
}

/* Called when userspace closes the device */
static int sensor_release(struct inode *inode,
                          struct file *file)
{
    pr_info("embedded_sensor: Device closed\n");

    return 0;
}

/* Operations supported by our character device */
static const struct file_operations sensor_fops = {
    .owner   = THIS_MODULE,
    .open    = sensor_open,
    .release = sensor_release,
};

static int __init embedded_sensor_init(void)
{
    int ret;

    pr_info("embedded_sensor: Initializing\n");

    /* 1. Allocate device number */
    ret = alloc_chrdev_region(
        &dev_num, 0, 1, "embedded_sensor"
    );

    if (ret < 0) {
        pr_err("Device number allocation failed\n");
        return ret;
    }

    /* 2. Initialise character device */
    cdev_init(&sensor_cdev, &sensor_fops);

    sensor_cdev.owner = THIS_MODULE;

    /* 3. Register character device */
    ret = cdev_add(&sensor_cdev, dev_num, 1);

    if (ret < 0) {
        pr_err("cdev_add failed\n");
        goto error_unregister;
    }

    /* 4. Create device class */
#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 4, 0)
    sensor_class = class_create("embedded_sensor");
#else
    sensor_class = class_create(THIS_MODULE, "embedded_sensor");
#endif

    if (IS_ERR(sensor_class)) {
        ret = PTR_ERR(sensor_class);
        pr_err("Class creation failed\n");
        goto error_cdev;
    }

    /* 5. Create device object and device node */
    sensor_device = device_create(
        sensor_class,
        NULL,
        dev_num,
        NULL,
        "embedded_sensor"
    );

    if (IS_ERR(sensor_device)) {
        ret = PTR_ERR(sensor_device);
        pr_err("Device creation failed\n");
        goto error_class;
    }

    pr_info("embedded_sensor: Driver registered\n");
    pr_info("Major = %u, Minor = %u\n",
            MAJOR(dev_num), MINOR(dev_num));

    return 0;

/* Reverse-order cleanup */
error_class:
    class_destroy(sensor_class);

error_cdev:
    cdev_del(&sensor_cdev);

error_unregister:
    unregister_chrdev_region(dev_num, 1);

    return ret;
}

static void __exit embedded_sensor_exit(void)
{
    device_destroy(sensor_class, dev_num);

    class_destroy(sensor_class);

    cdev_del(&sensor_cdev);

    unregister_chrdev_region(dev_num, 1);

    pr_info("embedded_sensor: Driver unregistered\n");
}

module_init(embedded_sensor_init);
module_exit(embedded_sensor_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Karthi");
MODULE_DESCRIPTION("Character device with open and release operations");
