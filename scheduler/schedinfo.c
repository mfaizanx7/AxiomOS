#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/sched.h>
#include <linux/sched/signal.h>
#include <linux/rcupdate.h>

#define PROC_NAME "schedinfo_g1"

static int policy_filter = -1;
static int nice_filter = -21;

module_param(policy_filter, int, 0644);
module_param(nice_filter, int, 0644);

MODULE_PARM_DESC(policy_filter,
                 "Scheduling policy filter; -1 means all");

MODULE_PARM_DESC(nice_filter,
                 "Nice value filter; -21 means all");

static const char *policy_name(unsigned int policy)
{
    switch (policy) {
    case SCHED_NORMAL:
        return "NORMAL";
    case SCHED_FIFO:
        return "FIFO";
    case SCHED_RR:
        return "RR";
    case SCHED_BATCH:
        return "BATCH";
    case SCHED_IDLE:
        return "IDLE";
    case SCHED_DEADLINE:
        return "DEADLINE";
    default:
        return "UNKNOWN";
    }
}

static int schedinfo_show(struct seq_file *m, void *v)
{
    struct task_struct *task;
    unsigned int policy;
    int nice;
    unsigned long nvcsw, nivcsw;
    unsigned int count = 0;
    char comm[TASK_COMM_LEN];

    seq_puts(m, "AXIOM OS - SCHEDULER MONITOR\n");
    seq_puts(m, "Group: 01\n");
    seq_puts(m, "Configured RR Quantum: 100 ms\n\n");

    seq_printf(m,
        "%-7s %-18s %-6s %-10s %-12s %-12s\n",
        "PID", "PROCESS", "NICE", "POLICY",
        "VOLUNTARY", "INVOLUNTARY");

    rcu_read_lock();

    for_each_process(task) {
        policy = READ_ONCE(task->policy);
        nice = task_nice(task);

        if (policy_filter != -1 &&
            policy != policy_filter)
            continue;

        if (nice_filter != -21 &&
            nice != nice_filter)
            continue;

        nvcsw = READ_ONCE(task->nvcsw);
        nivcsw = READ_ONCE(task->nivcsw);

        get_task_comm(comm, task);

        seq_printf(m,
            "%-7d %-18s %-6d %-10s %-12lu %-12lu\n",
            task_pid_nr(task),
            comm,
            nice,
            policy_name(policy),
            nvcsw,
            nivcsw);

        count++;
    }

    rcu_read_unlock();

    seq_printf(m, "\nTotal processes: %u\n", count);

    return 0;
}

static int schedinfo_open(struct inode *inode,
                          struct file *file)
{
    return single_open(file, schedinfo_show, NULL);
}

static const struct proc_ops schedinfo_ops = {
    .proc_open = schedinfo_open,
    .proc_read = seq_read,
    .proc_lseek = seq_lseek,
    .proc_release = single_release,
};

static int __init schedinfo_init(void)
{
    if (!proc_create(PROC_NAME, 0444, NULL,
                     &schedinfo_ops))
        return -ENOMEM;

    pr_info("AxiomOS: Scheduler monitor loaded\n");

    return 0;
}

static void __exit schedinfo_exit(void)
{
    remove_proc_entry(PROC_NAME, NULL);

    pr_info("AxiomOS: Scheduler monitor unloaded\n");
}

module_init(schedinfo_init);
module_exit(schedinfo_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Muhammad Asawar - 242723");
MODULE_DESCRIPTION("AxiomOS Group 1 Scheduler Monitor");
MODULE_VERSION("1.0");
