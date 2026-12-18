# Linux Kernel Module and Device Driver Development

## Practical Study of `/proc`, `/sys`, and `/dev`

## 1. Project Overview

This project explores how Linux exposes kernel information and hardware interfaces to userspace applications.

The main objective is to understand Linux kernel modules, virtual filesystems, character device drivers, the Virtual File System (VFS), and communication between userspace and kernel space.

The project focuses on three important Linux interfaces:

- **`/proc`** – Provides process and kernel runtime information.
- **`/sys`** – Exposes the Linux kernel device model, devices, drivers, buses, and configurable attributes.
- **`/dev`** – Provides device nodes through which userspace applications communicate with kernel device drivers.

The final character-device project is a simulated sensor driver accessible through:

```text
/dev/embedded_sensor
```

The driver demonstrates device registration, file operations, data transfer, ioctl commands, and synchronization.

---

## 2. Project Objectives

- Understand the Linux kernel module architecture.
- Explore `/proc`, `/sys`, and `/dev`.
- Understand character and block device nodes.
- Learn major and minor device numbers.
- Develop custom kernel modules.
- Create custom procfs and sysfs interfaces.
- Register a character device using the Linux character-device subsystem.
- Implement `open()`, `release()`, `read()`, and `write()`.
- Understand userspace-to-kernel data transfer.
- Implement device-control commands using `ioctl()`.
- Protect shared kernel data using mutexes.
- Test kernel modules using userspace C applications.

---

# 3. Understanding `/proc`, `/sys`, and `/dev`

## 3.1 `/proc` – Process and Kernel Information

`/proc` is a virtual filesystem that provides information about running processes and kernel runtime state.

It is not a normal directory containing permanent files on the SD card.

The kernel generates the information when userspace accesses the corresponding entries.

### Important `/proc` entries

| Path               | Purpose                    |
| ------------------ | -------------------------- |
| `/proc/cpuinfo`    | CPU information            |
| `/proc/meminfo`    | Memory statistics          |
| `/proc/interrupts` | Interrupt statistics       |
| `/proc/modules`    | Loaded kernel modules      |
| `/proc/uptime`     | System uptime              |
| `/proc/version`    | Kernel version information |
| `/proc/PID/status` | Process status             |
| `/proc/PID/maps`   | Process memory mappings    |

### Useful commands

```bash
cat /proc/cpuinfo
cat /proc/meminfo
cat /proc/interrupts
cat /proc/modules
cat /proc/uptime
```

### Custom procfs interface

A kernel module can create its own entry under `/proc`.

For example, a custom module can expose information such as:

- Sensor status
- Measurement counter
- Simulated temperature
- Device operating state

The general implementation involves:

- `proc_create()` – Creates a procfs entry.
- `struct proc_ops` – Defines the operations supported by the entry.
- `single_open()` – Sets up a simple sequential-file reader.
- `seq_read()` – Provides userspace read handling through the seq_file framework.
- `seq_printf()` – Formats information for userspace.
- `proc_remove()` – Removes the procfs entry.

### Conceptual data flow

```text
Userspace application
        |
        | read()
        v
     /proc entry
        |
        v
    VFS / procfs
        |
        v
Kernel module callback
        |
        v
Generate information
        |
        v
Userspace receives text
```

**Important:** Reading a procfs entry does not necessarily access physical hardware. The module may simply return information stored in kernel memory.

---

## 3.2 `/sys` – Linux Kernel Device Model

`/sys` is another virtual filesystem, implemented through sysfs.

It exposes the kernel object model and relationships between devices, drivers, buses, classes, and modules.

Unlike `/proc`, which primarily exposes process and kernel runtime information, `/sys` focuses on kernel objects and device-related information.

### Important directories

| Path             | Purpose                               |
| ---------------- | ------------------------------------- |
| `/sys/devices/`  | Physical and logical device hierarchy |
| `/sys/class/`    | Devices grouped by functional class   |
| `/sys/bus/`      | Bus devices and their drivers         |
| `/sys/module/`   | Loaded kernel module information      |
| `/sys/firmware/` | Firmware-related interfaces           |

### Explore sysfs

```bash
ls /sys/
ls /sys/devices/
ls /sys/class/
ls /sys/bus/
ls /sys/module/
```

### Custom sysfs interface

A kernel module can expose attributes through sysfs.

The general mechanisms include:

- `struct kobject` – Represents a kernel object.
- `struct attribute` – Describes an attribute.
- `show()` – Generates information when userspace reads an attribute.
- `store()` – Processes data written by userspace.
- `sysfs_create_group()` – Creates a group of attributes.
- `sysfs_remove_group()` – Removes the attribute group.

A simulated sensor module can expose attributes such as:

- Temperature
- Device status
- Enable/disable state
- Measurement counter

The exact attribute names and directory paths depend on the implementation.

### Conceptual data flow

Reading an attribute:

```text
Userspace
    |
    | cat attribute
    v
/sys/.../attribute
    |
    v
VFS / sysfs
    |
    v
Kernel show() callback
    |
    v
Return formatted information
```

Writing an attribute:

```text
Userspace
    |
    | echo value > attribute
    v
/sys/.../attribute
    |
    v
VFS / sysfs
    |
    v
Kernel store() callback
    |
    v
Update driver state
```

**Important:** A sysfs attribute is not a hardware device node. It is an interface to a kernel object's attributes. A `store()` callback may update software state or configure hardware, depending on the driver.

---

## 3.3 `/dev` – Device Interface

`/dev` contains device nodes through which userspace applications access device drivers.

Examples:

| Device node            | Purpose                                       |
| ---------------------- | --------------------------------------------- |
| `/dev/null`            | Discards written data                         |
| `/dev/zero`            | Provides zero-filled data                     |
| `/dev/ttyAMA0`         | Serial interface, when present                |
| `/dev/i2c-1`           | I²C adapter interface, when present           |
| `/dev/spidev0.0`       | SPI userspace interface, when configured      |
| `/dev/gpiochip0`       | GPIO character-device interface, when present |
| `/dev/embedded_sensor` | Our custom character device                   |

### Character devices and block devices

**Character devices**

Transfer data through stream-like operations.

Examples include UARTs, GPIO interfaces and custom character devices.

**Block devices**

Provide block-oriented storage access.

Examples include SD cards and storage devices.

Check a device node:

```bash
ls -l /dev/embedded_sensor
```

Example format:

```text
crw------- 1 root root 240, 0 ... /dev/embedded_sensor
```

The important fields are:

- `c` – Character device.
- `240` – Example major number.
- `0` – Example minor number.

The actual major and minor numbers depend on registration.

### Important distinction

A device node is not the driver itself.

The device node identifies a device number. The kernel uses that number to route operations to the registered character-device implementation.

---

# 4. Project Architecture

The project demonstrates three different ways of exposing kernel functionality.

```text
                 USERSPACE
                     |
          +----------+----------+
          |          |          |
          v          v          v
        /proc       /sys       /dev
          |          |          |
          v          v          v
        procfs      sysfs      devtmpfs
          |          |          |
          v          v          v
      proc_ops    show/store  VFS / cdev
          |          |          |
          v          v          v
       Kernel module / device driver
                     |
                     v
              Kernel data/state
                     |
                     v
             Hardware (if present)
```

The three interfaces have different purposes:

| Interface | Main responsibility                                 |
| --------- | --------------------------------------------------- |
| `/proc`   | Process and kernel runtime information              |
| `/sys`    | Kernel objects, device relationships and attributes |
| `/dev`    | Device data and control operations                  |

They are not interchangeable.

---

# 5. Custom Character Device Driver – `embedded_sensor`

## 5.1 Driver overview

The main character-driver implementation is:

```text
embedded_sensor.c
```

The driver creates a character device named:

```text
/dev/embedded_sensor
```

It uses a simulated sensor buffer stored in kernel memory.

```c
static char sensor_buffer[128];
static size_t data_size;
static int sensor_enabled;
```

### Explanation

**`sensor_buffer[128]`**

Stores up to 128 bytes of simulated sensor data.

This is a kernel-memory buffer, not the userspace application's buffer.

**`data_size`**

Tracks how many bytes currently contain valid data.

Buffer capacity and valid-data length are different concepts.

For example:

```text
Buffer capacity = 128 bytes
Valid data      = 25 bytes
Remaining space = 103 bytes
```

**`sensor_enabled`**

Represents the simulated sensor's enabled or disabled state.

- `0` – Disabled.
- `1` – Enabled.

These variables represent software state. This version of the project does not communicate with a physical sensor.

---

## 5.2 Character-device registration

The driver uses Linux character-device APIs.

Important structures and functions:

| API                     | Purpose                                     |
| ----------------------- | ------------------------------------------- |
| `dev_t`                 | Stores device number information            |
| `alloc_chrdev_region()` | Dynamically allocates a device-number range |
| `struct cdev`           | Represents the registered character device  |
| `cdev_init()`           | Initializes the cdev object                 |
| `cdev_add()`            | Registers the character device              |
| `cdev_del()`            | Removes the cdev registration               |

Conceptual initialization sequence:

```text
Module initialization
        |
        v
Allocate device number
        |
        v
Initialize cdev
        |
        v
Register cdev
        |
        v
Create device class
        |
        v
Create device object
        |
        v
/dev/embedded_sensor
```

The device class and device object also create the corresponding sysfs device-model representation.

### Device class and node creation

The implementation uses:

- `class_create()` – Creates a device class.
- `device_create()` – Creates the device object and requests device-node creation.
- `device_destroy()` – Removes the device object.
- `class_destroy()` – Removes the class.

The exact `class_create()` signature depends on the kernel version. On newer kernels, it uses the one-argument form.

---

# 6. File Operations

The driver uses:

```c
static const struct file_operations sensor_fops = {
    .owner          = THIS_MODULE,
    .open           = sensor_open,
    .release        = sensor_release,
    .read           = sensor_read,
    .write          = sensor_write,
    .unlocked_ioctl = sensor_ioctl,
};
```

`struct file_operations` is a collection of function pointers.

It tells the kernel which driver functions should handle userspace operations.

| Callback           | Purpose                                  |
| ------------------ | ---------------------------------------- |
| `sensor_open()`    | Called when the device is opened         |
| `sensor_release()` | Called when the open file is released    |
| `sensor_read()`    | Handles read requests                    |
| `sensor_write()`   | Handles write requests                   |
| `sensor_ioctl()`   | Handles device-specific control requests |

The VFS and character-device core use this registered callback table to dispatch operations to our driver.

## 6.1 `open()`

Userspace:

```c
fd = open("/dev/embedded_sensor", O_RDWR);
```

The kernel resolves the device path and invokes the driver's open callback.

The returned file descriptor is used for later operations.

## 6.2 `release()`

Userspace:

```c
close(fd);
```

The driver's release callback is invoked when the corresponding open-file instance is released.

## 6.3 `read()`

Userspace:

```c
read(fd, buffer, sizeof(buffer));
```

The driver:

1. Receives the userspace buffer pointer.
2. Checks the current file offset.
3. Calculates how many valid bytes remain.
4. Copies data from kernel memory into userspace.
5. Updates the file offset.
6. Returns the number of bytes read.

## 6.4 `write()`

Userspace:

```c
write(fd, buffer, strlen(buffer));
```

The driver:

1. Receives the userspace pointer and requested length.
2. Checks available kernel-buffer capacity.
3. Calculates the number of bytes to copy.
4. Copies data into the kernel buffer.
5. Updates the file offset and valid-data length.
6. Returns the number of bytes written.

---

# 7. Userspace and Kernel-Space Data Transfer

Linux separates userspace and kernel-space memory.

The driver must not blindly dereference pointers supplied by userspace.

It uses special helper functions.

## 7.1 `copy_from_user()`

Direction:

```text
Userspace buffer
       |
       v
copy_from_user()
       |
       v
Kernel buffer
```

Example:

```c
copy_from_user(kernel_buffer, user_buffer, count);
```

This copies data from a userspace address into kernel memory.

## 7.2 `copy_to_user()`

Direction:

```text
Kernel buffer
       |
       v
copy_to_user()
       |
       v
Userspace buffer
```

Example:

```c
copy_to_user(user_buffer, kernel_buffer, count);
```

This copies data from kernel memory into a userspace address.

### Error handling

Both functions return the number of bytes that could not be copied.

- `0` – Entire requested transfer succeeded.
- Non-zero – Some or all bytes could not be copied.

A driver commonly reports `-EFAULT` when a user-memory transfer fails.

`__user` is an annotation identifying a userspace pointer. It does not perform the transfer itself.

---

# 8. Device Control Using `ioctl()`

`ioctl()` allows applications to send device-specific control commands.

Our simulated sensor uses three commands:

```c
#define SENSOR_MAGIC 'S'

#define SENSOR_RESET   _IO(SENSOR_MAGIC, 1)
#define SENSOR_ENABLE  _IO(SENSOR_MAGIC, 2)
#define SENSOR_DISABLE _IO(SENSOR_MAGIC, 3)
```

### Command explanation

| Command          | Function                                                 |
| ---------------- | -------------------------------------------------------- |
| `SENSOR_RESET`   | Clears the simulated sensor buffer and valid-data length |
| `SENSOR_ENABLE`  | Sets `sensor_enabled` to 1                               |
| `SENSOR_DISABLE` | Sets `sensor_enabled` to 0                               |

The driver receives the request through:

```c
.unlocked_ioctl = sensor_ioctl
```

The callback examines the command using a `switch` statement.

Unknown commands return:

```c
return -ENOTTY;
```

### Userspace example

```c
ioctl(fd, SENSOR_ENABLE);
ioctl(fd, SENSOR_DISABLE);
ioctl(fd, SENSOR_RESET);
```

The ioctl command definitions must match between the kernel driver and userspace application.

For larger projects, place shared ioctl definitions in a common header file.

---

# 9. Synchronization – Mutex

The driver contains shared kernel data:

```c
static char sensor_buffer[128];
static size_t data_size;
static int sensor_enabled;
```

Multiple applications may access the same shared state.

Without synchronization, concurrent operations can produce race conditions.

The driver uses a mutex:

```c
#include <linux/mutex.h>

static DEFINE_MUTEX(sensor_mutex);
```

### Locking

```c
mutex_lock(&sensor_mutex);

/* Access shared data */

mutex_unlock(&sensor_mutex);
```

The mutex ensures that only one execution context at a time holds the lock.

### Interruptible locking

```c
if (mutex_lock_interruptible(&sensor_mutex))
    return -ERESTARTSYS;
```

This allows a waiting task to stop waiting if an appropriate signal interrupts it.

### Mutex versus spinlock

| Mutex                                                                       | Spinlock                                                       |
| --------------------------------------------------------------------------- | -------------------------------------------------------------- |
| Can sleep while waiting                                                     | Busy-waits                                                     |
| Used in process context                                                     | Used in atomic/interrupt-sensitive contexts                    |
| Suitable when code may sleep                                                | Critical section must not sleep                                |
| Can be held across user-memory copying, though this may increase contention | Must not be held across `copy_to_user()` or `copy_from_user()` |

For our normal character-device read, write, and ioctl operations, a mutex is the appropriate starting mechanism.

---

# 10. Userspace Test Application

The userspace application communicates with the kernel driver through `/dev/embedded_sensor`.

A typical test sequence:

```c
int fd;

fd = open("/dev/embedded_sensor", O_RDWR);

write(fd, "Temperature: 35 degrees C\n", 27);

lseek(fd, 0, SEEK_SET);

read(fd, buffer, sizeof(buffer));

ioctl(fd, SENSOR_ENABLE);
ioctl(fd, SENSOR_DISABLE);
ioctl(fd, SENSOR_RESET);

close(fd);
```

The application uses ordinary Linux system calls.

It does not directly access the driver's kernel buffer.

**Note:** The write length should be calculated using `strlen()` rather than hardcoded when possible. The example length above is illustrative; always ensure the length matches the actual string.

---

# 11. Build and Load the Kernel Module

## Requirements

- Raspberry Pi 5
- Raspberry Pi OS
- Linux kernel headers matching the running kernel
- GCC
- Make
- Userspace C compiler

Check the running kernel:

```bash
uname -r
```

Check the kernel build directory:

```bash
ls -l /lib/modules/$(uname -r)/build
```

## Build

The kernel module Makefile uses the running kernel's build system.

Typical build command:

```bash
make
```

Expected module output:

```text
embedded_sensor.ko
```

Compile the userspace test application:

```bash
gcc sensor_app.c -o sensor_app
```

## Load the module

```bash
sudo insmod embedded_sensor.ko
```

Check loaded modules:

```bash
lsmod | grep embedded_sensor
```

Inspect kernel messages:

```bash
sudo dmesg | tail -20
```

Check the device node:

```bash
ls -l /dev/embedded_sensor
```

## Run the application

```bash
sudo ./sensor_app
```

## Unload the module

```bash
sudo rmmod embedded_sensor
```

Inspect kernel messages again:

```bash
sudo dmesg | tail -20
```

The module should clean up its device registration and allocated resources.

---

# 12. Inspect the Driver Through `/sys`

The device class and device object provide a sysfs representation.

The expected class directory is:

```text
/sys/class/embedded_sensor/
```

The device entry is:

```text
/sys/class/embedded_sensor/embedded_sensor/
```

Inspect it:

```bash
ls -l /sys/class/embedded_sensor/
ls -l /sys/class/embedded_sensor/embedded_sensor/
```

Check the device-number attribute:

```bash
cat /sys/class/embedded_sensor/embedded_sensor/dev
```

This reports the major and minor device numbers.

Inspect the resolved device-model path:

```bash
readlink -f /sys/class/embedded_sensor/embedded_sensor
```

This helps show the relationship between the class entry and the underlying device object.

Remember:

- `/dev/embedded_sensor` is the userspace device node.
- `/sys/class/embedded_sensor/embedded_sensor` is its device-model representation.
- They refer to the same registered device through different interfaces.

---

# 13. Important Kernel Concepts Learned

| Concept            | Understanding                                                |
| ------------------ | ------------------------------------------------------------ |
| Kernel module      | Dynamically loadable kernel code                             |
| VFS                | Common filesystem interface                                  |
| `struct inode`     | Represents a filesystem object                               |
| `struct file`      | Represents an open-file instance                             |
| File descriptor    | Userspace handle for an open file                            |
| `struct cdev`      | Character-device registration object                         |
| `file_operations`  | Driver callback table                                        |
| Kernel buffer      | Memory used by the driver                                    |
| Userspace buffer   | Memory belonging to the application                          |
| File offset        | Current position for file operations                         |
| `copy_to_user()`   | Kernel-to-userspace transfer                                 |
| `copy_from_user()` | Userspace-to-kernel transfer                                 |
| `ioctl()`          | Device-specific control interface                            |
| Mutex              | Protects shared data                                         |
| Spinlock           | Protects short critical sections where sleeping is forbidden |
| procfs             | Kernel and process information interface                     |
| sysfs              | Kernel object and device attribute interface                 |
| devtmpfs           | Provides device nodes under `/dev`                           |

---

# 14. Project Limitations and Future Improvements

The current sensor character device is a simulated driver.

It demonstrates Linux driver architecture and userspace communication, but it does not yet acquire measurements from a physical sensor.

Potential future improvements:

1. Connect a real I²C sensor such as the MPU6500.
2. Implement actual I²C communication through the Linux I²C subsystem.
3. Expose sensor measurements through the Industrial I/O (IIO) subsystem.
4. Add interrupt-driven data acquisition.
5. Implement buffered sensor data transfer.
6. Add robust locking and error handling.
7. Integrate Device Tree matching and automatic device discovery.
8. Test the driver under concurrent userspace access.

---

# 15. Final Learning Outcome

- Exploring Linux virtual filesystems: `/proc` and `/sys`.
- Understanding device nodes and major/minor numbers in `/dev`.
- Developing and loading Linux kernel modules.
- Registering a custom character device.
- Implementing file operations.
- Understanding VFS and driver callbacks.
- Safely transferring data between userspace and kernel space.
- Implementing ioctl-based device control.
- Protecting shared driver data using mutex synchronization.

**Final project:** A simulated Linux character device driver accessible through `/dev/embedded_sensor`, with a foundation in procfs, sysfs, VFS, and kernel-module development.

This project forms the foundation for further work in Embedded Linux, Linux device drivers, hardware interfacing, and automotive embedded systems.
