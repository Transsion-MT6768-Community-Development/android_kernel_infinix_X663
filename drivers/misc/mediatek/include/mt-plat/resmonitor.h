/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _MT_PLAT_RESMONITOR_H
#define _MT_PLAT_RESMONITOR_H

#include <linux/types.h>

struct proc_dir_entry;
struct task_struct;
struct sighand_struct;

extern struct proc_dir_entry *rlk_monitor_parent;

extern int get_batteryId(void);
extern struct task_struct *res_find_lock_task_mm(struct task_struct *p);
extern int res_get_batteryId(void);
extern struct task_struct *res_find_task_by_vpid(pid_t nr);
extern void res_thread_group_cputime_adjusted(struct task_struct *p,
					      u64 *ut, u64 *st);
extern u64 res_nsec_to_clock_t(u64 x);
extern struct sighand_struct *res_lock_task_sighand(struct task_struct *tsk,
						    unsigned long *flags);
extern void res_unlock_task_sighand(struct task_struct *tsk,
				    unsigned long *flags);

#endif /* _MT_PLAT_RESMONITOR_H */
