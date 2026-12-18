
#include <linux/init.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>

static struct proc_dir_entry *proc_entry;

/* Generates the information displayed by /proc/embedded_driver */
static int embedded_show(struct seq_file *m, void *v)
{
    seq_printf(m, "Device: Embedded Sensor\n");
    seq_printf(m, "Temperature: 32 C\n");
    seq_printf(m, "Status: Enabled\n");
    seq_printf(m, "Read Count: 10\n");

    return 0;
}

/* Called when userspace opens the proc entry */
static int embedded_open(struct inode *inode, struct file *file)
{
    return single_open(file, embedded_show, NULL);
}

/* Operations supported by our proc entry */
static const struct proc_ops embedded_proc_ops = {
    .proc_open    = embedded_open,
    .proc_read    = seq_read,
    .proc_lseek   = seq_lseek,
    .proc_release = single_release,
};

static int __init embedded_proc_init(void)
{
    proc_entry = proc_create(
        "embedded_driver",
        0444,
        NULL,
        &embedded_proc_ops
    );

    if (!proc_entry) {
        pr_err("embedded_proc: Failed to create proc entry\n");
        return -ENOMEM;
    }

    pr_info("embedded_proc: /proc/embedded_driver created\n");

    return 0;
}

static void __exit embedded_proc_exit(void)
{
    proc_remove(proc_entry);

    pr_info("embedded_proc: proc entry removed\n");
}

module_init(embedded_proc_init);
module_exit(embedded_proc_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Karthi");
MODULE_DESCRIPTION("Custom proc interface example");
