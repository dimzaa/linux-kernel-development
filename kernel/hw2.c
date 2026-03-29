
#include <linux/kernel.h>
#include <linux/sched.h>
#include <linux/cred.h>
#include <linux/errno.h>
#include <linux/capability.h>
#define BAN_GETPID_BIT 0
#define BAN_PIPE_BIT   1
#define BAN_KILL_BIT   2

asmlinkage long sys_hello(void) {
 printk("Hello, World!\n");
 return 0;
}
asmlinkage long sys_set_ban(int ban_getpid, int ban_pipe, int ban_kill)
{
    unsigned int new_mask = 0;
    if (ban_getpid < 0 || ban_pipe < 0 || ban_kill < 0){
        return -EINVAL;
    }
    if (!capable(CAP_SYS_ADMIN)){
        return -EPERM;
    }
    if (ban_getpid){
        new_mask |= (1 << BAN_GETPID_BIT);
    }
    if (ban_pipe){
        new_mask |= (1 << BAN_PIPE_BIT);
    }
    if (ban_kill){
        new_mask |= (1 << BAN_KILL_BIT);
    }
    current->hw2_ban_mask = new_mask;
    return 0;
}

asmlinkage long sys_get_ban(char ban)
{
    unsigned char mask = current->hw2_ban_mask;

    switch (ban) {
        case 'g':
            return (mask & (1 << BAN_GETPID_BIT)) ? 1 : 0;
        case 'p':
            return (mask & (1 << BAN_PIPE_BIT)) ? 1 : 0;
        case 'k':
            return (mask & (1 << BAN_KILL_BIT)) ? 1 : 0;
        default:
            return -EINVAL;
    }
}
asmlinkage long sys_check_ban(pid_t pid, char ban)
{
    struct task_struct *task;
    unsigned char bit;
    if (ban == 'g')
        bit = BAN_GETPID_BIT;
    else if (ban == 'p')
        bit = BAN_PIPE_BIT;
    else if (ban == 'k')
        bit = BAN_KILL_BIT;
    else
        return -EINVAL;

    if (current->hw2_ban_mask & (1 << bit))
        return -EPERM;

    rcu_read_lock();
    task = pid_task(find_vpid(pid), PIDTYPE_PID);
    if (!task) {
        rcu_read_unlock();
        return -ESRCH;
    }

    bit = !!(task->hw2_ban_mask & (1 << bit));
    rcu_read_unlock();
    return bit;
}
asmlinkage long sys_flip_ban_branch(int height, char ban)
{
    struct task_struct *parent;
    unsigned char bit;
    int fl = 0;
    if (height <= 0){
        return -EINVAL;
    }
    switch (ban) {
        case 'g': bit = BAN_GETPID_BIT; break;
        case 'p': bit = BAN_PIPE_BIT;   break;
        case 'k': bit = BAN_KILL_BIT;   break;
        default:
            return -EINVAL;
    }
    if (current->hw2_ban_mask & (1 << bit))
        return -EPERM;

    for (parent = current->parent; parent && height > 0; parent = parent->parent, height--) {
        parent->hw2_ban_mask ^= (1 << bit);
        fl++;
        if (parent->pid == 1)
            break;
    }
    return fl;
}


