#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/mm.h>
#include <linux/sched.h>
#include <linux/sched/mm.h>
#include <linux/sched/task.h>
#include <linux/pid.h>
#include <linux/rcupdate.h>
#include <linux/uaccess.h>
#include <linux/sysinfo.h>

#define PROC_NAME "memstat_g1"

static int selected_pid = 1;
static unsigned int threshold_mb = 72;

module_param(threshold_mb, uint, 0644);

MODULE_PARM_DESC(threshold_mb,
                 "Memory warning threshold in MB");

static int memstat_show(struct seq_file *m, void *v)
{
    struct sysinfo ram;
    struct task_struct *task;
    struct pid *pid_ref;
    struct mm_struct *mm;
    struct vm_area_struct *vma;

    unsigned long virtual_kb;
    unsigned long resident_kb;
    unsigned long resident_pages;

    int target_pid = READ_ONCE(selected_pid);
    unsigned int threshold = READ_ONCE(threshold_mb);

    char comm[TASK_COMM_LEN];

    si_meminfo(&ram);

    seq_puts(m, "AXIOM OS - MEMORY MONITOR\n");
    seq_puts(m, "Group: 01\n\n");

    seq_printf(m, "Total RAM: %llu KB\n",
        (unsigned long long)ram.totalram *
        ram.mem_unit / 1024);

    seq_printf(m, "Free RAM: %llu KB\n",
        (unsigned long long)ram.freeram *
        ram.mem_unit / 1024);

    seq_printf(m, "Warning Threshold: %u MB\n",
               threshold);

    pid_ref = find_get_pid(target_pid);

    if (!pid_ref) {
        seq_printf(m, "\nPID %d not found\n", target_pid);
        return 0;
    }

    task = get_pid_task(pid_ref, PIDTYPE_PID);

    put_pid(pid_ref);

    if (!task) {
        seq_puts(m, "\nProcess no longer exists\n");
        return 0;
    }

    get_task_comm(comm, task);

    mm = get_task_mm(task);

    if (!mm) {
        seq_puts(m, "\nProcess has no user memory\n");
        put_task_struct(task);
        return 0;
    }

    mmap_read_lock(mm);

    virtual_kb = mm->total_vm * (PAGE_SIZE / 1024);

    resident_pages = get_mm_rss(mm);

    resident_kb = resident_pages * (PAGE_SIZE / 1024);

    seq_puts(m, "\nPROCESS MEMORY INFORMATION\n");

    seq_printf(m, "PID: %d\n", target_pid);
    seq_printf(m, "Process: %s\n", comm);

    seq_printf(m, "Virtual Memory: %lu KB\n",
               virtual_kb);

    seq_printf(m, "Resident Memory: %lu KB\n",
               resident_kb);

    seq_printf(m, "Resident Pages: %lu\n",
               resident_pages);

    seq_printf(m, "Memory Areas: %d\n",
               mm->map_count);

    seq_printf(m, "Minor Page Faults: %lu\n",
               READ_ONCE(task->min_flt));

    seq_printf(m, "Major Page Faults: %lu\n",
               READ_ONCE(task->maj_flt));

    if ((u64)resident_kb > (u64)threshold * 1024) {

        seq_puts(m, "\nWARNING: Memory threshold exceeded!\n");

        pr_warn_ratelimited(
            "AxiomOS: PID %d (%s) exceeds %u MB threshold\n",
            target_pid, comm, threshold);

    } else {

        seq_puts(m, "\nMemory Status: NORMAL\n");
    }

    seq_puts(m, "\nVIRTUAL MEMORY AREAS\n");

    seq_puts(m, "START ADDRESS     END ADDRESS       PERMISSIONS\n");

    {
        VMA_ITERATOR(vmi, mm, 0);

        for_each_vma(vmi, vma) {

            seq_printf(m, "%016lx  %016lx  %c%c%c%c\n",
                vma->vm_start,
                vma->vm_end,

                vma->vm_flags & VM_READ ? 'r' : '-',
                vma->vm_flags & VM_WRITE ? 'w' : '-',
                vma->vm_flags & VM_EXEC ? 'x' : '-',
                vma->vm_flags & VM_SHARED ? 's' : 'p');
        }
    }

    mmap_read_unlock(mm);

    mmput(mm);

    put_task_struct(task);

    return 0;
}

static ssize_t memstat_write(struct file *file,
                             const char __user *buffer,
                             size_t count,
                             loff_t *pos)
{
    char input[32];
    int pid;

    if (count == 0 || count >= sizeof(input))
        return -EINVAL;

    if (copy_from_user(input, buffer, count))
        return -EFAULT;

    input[count] = '\0';

    if (kstrtoint(input, 10, &pid) || pid <= 0)
        return -EINVAL;

    WRITE_ONCE(selected_pid, pid);

    return count;
}

static int memstat_open(struct inode *inode,
                        struct file *file)
{
    return single_open(file, memstat_show, NULL);
}

static const struct proc_ops memstat_ops = {

    .proc_open = memstat_open,
    .proc_read = seq_read,
    .proc_write = memstat_write,
    .proc_lseek = seq_lseek,
    .proc_release = single_release,
};

static int __init memstat_init(void)
{
    if (!proc_create(PROC_NAME, 0600, NULL,
                     &memstat_ops))
        return -ENOMEM;

    pr_info("AxiomOS: Memory monitor loaded\n");

    return 0;
}

static void __exit memstat_exit(void)
{
    remove_proc_entry(PROC_NAME, NULL);

    pr_info("AxiomOS: Memory monitor unloaded\n");
}

module_init(memstat_init);
module_exit(memstat_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Muhammad Abbas - 242703");
MODULE_DESCRIPTION("AxiomOS Group 1 Memory Monitor");
MODULE_VERSION("1.0");
