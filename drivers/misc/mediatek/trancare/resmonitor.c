// SPDX-License-Identifier: GPL-2.0
#include <linux/init.h>
#include <linux/module.h>
#include <linux/export.h>
#include <linux/proc_fs.h>
#include <linux/jiffies.h>
#include <linux/oom.h>
#include <linux/sched.h>
#include <linux/sched/cputime.h>
#include <linux/sched/signal.h>
#include <mt-plat/resmonitor.h>

struct proc_dir_entry *rlk_monitor_parent;
EXPORT_SYMBOL(rlk_monitor_parent);

struct task_struct *res_find_lock_task_mm(struct task_struct *p)
{
	return find_lock_task_mm(p);
}
EXPORT_SYMBOL(res_find_lock_task_mm);

int res_get_batteryId(void)
{
	return get_batteryId();
}
EXPORT_SYMBOL(res_get_batteryId);

struct task_struct *res_find_task_by_vpid(pid_t nr)
{
	return find_task_by_vpid(nr);
}
EXPORT_SYMBOL(res_find_task_by_vpid);

void res_thread_group_cputime_adjusted(struct task_struct *p, u64 *ut, u64 *st)
{
	thread_group_cputime_adjusted(p, ut, st);
}
EXPORT_SYMBOL(res_thread_group_cputime_adjusted);

u64 res_nsec_to_clock_t(u64 x)
{
	return nsec_to_clock_t(x);
}
EXPORT_SYMBOL(res_nsec_to_clock_t);

struct sighand_struct *res_lock_task_sighand(struct task_struct *tsk,
					     unsigned long *flags)
{
	return __lock_task_sighand(tsk, flags);
}
EXPORT_SYMBOL(res_lock_task_sighand);

void res_unlock_task_sighand(struct task_struct *tsk, unsigned long *flags)
{
	spin_unlock_irqrestore(&tsk->sighand->siglock, *flags);
}
EXPORT_SYMBOL(res_unlock_task_sighand);

static int __init resmonitor_init(void)
{
	rlk_monitor_parent = proc_mkdir("resource_monitor", NULL);
	return 0;
}
module_init(resmonitor_init);
