#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/uaccess.h>
#include <linux/mutex.h>
#include <linux/wait.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/ioctl.h>
#include <linux/atomic.h>

#define DEVICE_NAME "group1"
#define CLASS_NAME "axiomos"
#define BUFFER_SIZE 2048

#define AXIOM_CLEAR _IO('A', 1)
#define AXIOM_GET_COUNT _IOR('A', 2, unsigned int)

static dev_t dev_number;
static struct cdev axiom_cdev;
static struct class *axiom_class;
static struct device *axiom_device;

static char device_buffer[BUFFER_SIZE];

static size_t data_size;

static DEFINE_MUTEX(buffer_lock);
static DECLARE_WAIT_QUEUE_HEAD(read_queue);

static atomic64_t total_opens = ATOMIC64_INIT(0);
static atomic64_t total_read = ATOMIC64_INIT(0);
static atomic64_t total_written = ATOMIC64_INIT(0);

static int axiom_open(struct inode *inode,
                      struct file *file)
{
    atomic64_inc(&total_opens);

    return nonseekable_open(inode, file);
}

static int axiom_release(struct inode *inode,
                         struct file *file)
{
    return 0;
}

static ssize_t axiom_read(struct file *file,
                          char __user *buffer,
                          size_t count,
                          loff_t *offset)
{
    size_t bytes;
    int ret;

    if (count == 0)
        return 0;

    for (;;) {

        if (mutex_lock_interruptible(&buffer_lock))
            return -ERESTARTSYS;

        if (data_size > 0)
            break;

        mutex_unlock(&buffer_lock);

        if (file->f_flags & O_NONBLOCK)
            return -EAGAIN;

        ret = wait_event_interruptible(
            read_queue,
            READ_ONCE(data_size) > 0
        );

        if (ret)
            return ret;
    }

    bytes = min(count, data_size);

    if (copy_to_user(buffer, device_buffer, bytes)) {

        mutex_unlock(&buffer_lock);

        return -EFAULT;
    }

    memmove(device_buffer,
            device_buffer + bytes,
            data_size - bytes);

    WRITE_ONCE(data_size, data_size - bytes);

    atomic64_add(bytes, &total_read);

    mutex_unlock(&buffer_lock);

    return bytes;
}

static ssize_t axiom_write(struct file *file,
                           const char __user *buffer,
                           size_t count,
                           loff_t *offset)
{
    size_t bytes;
    size_t available;

    if (count == 0)
        return 0;

    if (mutex_lock_interruptible(&buffer_lock))
        return -ERESTARTSYS;

    available = BUFFER_SIZE - data_size;

    if (available == 0) {

        mutex_unlock(&buffer_lock);

        return -ENOSPC;
    }

    bytes = min(count, available);

    if (copy_from_user(device_buffer + data_size,
                       buffer, bytes)) {

        mutex_unlock(&buffer_lock);

        return -EFAULT;
    }

    WRITE_ONCE(data_size, data_size + bytes);

    atomic64_add(bytes, &total_written);

    mutex_unlock(&buffer_lock);

    wake_up_interruptible(&read_queue);

    return bytes;
}

static long axiom_ioctl(struct file *file,
                        unsigned int cmd,
                        unsigned long arg)
{
    unsigned int count;

    switch (cmd) {

    case AXIOM_CLEAR:

        mutex_lock(&buffer_lock);

        memset(device_buffer, 0, BUFFER_SIZE);

        WRITE_ONCE(data_size, 0);

        mutex_unlock(&buffer_lock);

        return 0;

    case AXIOM_GET_COUNT:

        mutex_lock(&buffer_lock);

        count = data_size;

        mutex_unlock(&buffer_lock);

        if (copy_to_user((void __user *)arg,
                         &count, sizeof(count)))
            return -EFAULT;

        return 0;

    default:

        return -ENOTTY;
    }
}

static const struct file_operations axiom_fops = {

    .owner = THIS_MODULE,
    .open = axiom_open,
    .release = axiom_release,
    .read = axiom_read,
    .write = axiom_write,
    .unlocked_ioctl = axiom_ioctl,
};

static int driver_stats_show(struct seq_file *m,
                              void *v)
{
    size_t used;

    mutex_lock(&buffer_lock);

    used = data_size;

    mutex_unlock(&buffer_lock);

    seq_puts(m, "AXIOM OS - DEVICE DRIVER\n");

    seq_printf(m, "Device: /dev/%s\n",
               DEVICE_NAME);

    seq_printf(m, "Major Number: %u\n",
               MAJOR(dev_number));

    seq_printf(m, "Minor Number: %u\n",
               MINOR(dev_number));

    seq_printf(m, "Buffer Capacity: %d bytes\n",
               BUFFER_SIZE);

    seq_printf(m, "Buffer Used: %zu bytes\n",
               used);

    seq_printf(m, "Buffer Available: %zu bytes\n",
               BUFFER_SIZE - used);

    seq_printf(m, "Total Opens: %lld\n",
               (long long)atomic64_read(&total_opens));

    seq_printf(m, "Total Bytes Read: %lld\n",
               (long long)atomic64_read(&total_read));

    seq_printf(m, "Total Bytes Written: %lld\n",
               (long long)atomic64_read(&total_written));

    return 0;
}

static int driver_stats_open(struct inode *inode,
                              struct file *file)
{
    return single_open(file, driver_stats_show, NULL);
}

static const struct proc_ops stats_ops = {

    .proc_open = driver_stats_open,
    .proc_read = seq_read,
    .proc_lseek = seq_lseek,
    .proc_release = single_release,
};

static int __init axiom_driver_init(void)
{
    int ret;

    ret = alloc_chrdev_region(
        &dev_number, 0, 1, DEVICE_NAME
    );

    if (ret < 0)
        return ret;

    cdev_init(&axiom_cdev, &axiom_fops);

    axiom_cdev.owner = THIS_MODULE;

    ret = cdev_add(&axiom_cdev, dev_number, 1);

    if (ret)
        goto unregister;

    axiom_class = class_create(CLASS_NAME);

    if (IS_ERR(axiom_class)) {

        ret = PTR_ERR(axiom_class);

        goto delete_cdev;
    }

    axiom_device = device_create(
        axiom_class, NULL,
        dev_number, NULL, DEVICE_NAME
    );

    if (IS_ERR(axiom_device)) {

        ret = PTR_ERR(axiom_device);

        goto destroy_class;
    }

    if (!proc_create("driverstats_g1", 0444,
                     NULL, &stats_ops)) {

        ret = -ENOMEM;

        goto destroy_device;
    }

    pr_info("AxiomOS: /dev/group1 initialized\n");

    pr_info("AxiomOS: Driver buffer = %d bytes\n",
            BUFFER_SIZE);

    return 0;

destroy_device:

    device_destroy(axiom_class, dev_number);

destroy_class:

    class_destroy(axiom_class);

delete_cdev:

    cdev_del(&axiom_cdev);

unregister:

    unregister_chrdev_region(dev_number, 1);

    return ret;
}

static void __exit axiom_driver_exit(void)
{
    remove_proc_entry("driverstats_g1", NULL);

    device_destroy(axiom_class, dev_number);

    class_destroy(axiom_class);

    cdev_del(&axiom_cdev);

    unregister_chrdev_region(dev_number, 1);

    pr_info("AxiomOS: Device driver unloaded\n");
}

module_init(axiom_driver_init);
module_exit(axiom_driver_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Muhammad Ammar Jamshaid - 243347");
MODULE_DESCRIPTION("AxiomOS Custom Character Device");
MODULE_VERSION("1.0");
