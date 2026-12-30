// SPDX-License-Identifier: GPL-2.0
#include <linux/atomic.h>
#include <linux/cred.h>
#include <linux/export.h>
#include <linux/gfp.h>
#include <linux/idr.h>
#include <linux/irq_work.h>
#include <linux/kernel.h>
#include <linux/kthread.h>
#include <linux/module.h>
#include <linux/rcupdate.h>
#include <linux/sched.h>
#include <linux/sched/clock.h>
#include <linux/sched/task.h>
#include <linux/slab.h>

int fre_work_create(struct task_struct **task, const char *name,
		struct kthread_worker *worker, struct kthread_work *work,
		kthread_work_func_t func, int prio)
{
	struct task_struct *kthread;
	struct sched_param param;
	int ret;

	if (!name || !worker || !work || !func) {
		pr_err("FRE:failed to create fre thread: param err!\n");
		return -1;
	}

	kthread_init_worker(worker);
	kthread_init_work(work, func);

	kthread = kthread_create_on_node(kthread_worker_fn, worker,
			NUMA_NO_NODE, "%s", name);
	if (IS_ERR(kthread)) {
		pr_err("FRE:failed to create fre thread: %ld\n",
				PTR_ERR(kthread));
		return PTR_ERR(kthread);
	}

	if (prio) {
		if (prio > 99)
			prio = 99;
		param.sched_priority = prio;
		ret = sched_setscheduler_nocheck(kthread, SCHED_FIFO, &param);
		if (ret) {
			kthread_stop(kthread);
			pr_err("FRE:%s: failed to set SCHED_FIFO\n",
					"fre_work_create");
			return ret;
		}
	}

	*task = kthread;
	return 0;
}
EXPORT_SYMBOL(fre_work_create);

int fre_irq_work_create(struct irq_work *work,
		void (*func)(struct irq_work *))
{
	if (!work || !func) {
		pr_err("FRE:failed to create fre irq thread, param err!\n");
		return -1;
	}

	init_irq_work(work, func);
	return 0;
}
EXPORT_SYMBOL(fre_irq_work_create);

void fre_work_stop(struct task_struct *task,
		struct kthread_worker *worker)
{
	if (!task || !worker)
		return;

	kthread_flush_worker(worker);
	kthread_stop(task);
}
EXPORT_SYMBOL(fre_work_stop);

int fre_irq_work_queue(struct irq_work *work)
{
	return irq_work_queue(work) & 1;
}
EXPORT_SYMBOL(fre_irq_work_queue);

int fre_kthread_queue_work(struct kthread_worker *worker,
		struct kthread_work *work)
{
	return kthread_queue_work(worker, work) & 1;
}
EXPORT_SYMBOL(fre_kthread_queue_work);

void fre_idr_preload(gfp_t gfp_mask)
{
	idr_preload(gfp_mask);
}
EXPORT_SYMBOL(fre_idr_preload);

void fre_idr_preload_end(void)
{
	idr_preload_end();
}
EXPORT_SYMBOL(fre_idr_preload_end);

int fre_idr_alloc(struct idr *idr, void *ptr, int start, int end,
		gfp_t gfp_mask)
{
	return idr_alloc(idr, ptr, start, end, gfp_mask);
}
EXPORT_SYMBOL(fre_idr_alloc);

void *fre_idr_replace(struct idr *idr, void *ptr, unsigned long id)
{
	return idr_replace(idr, ptr, id);
}
EXPORT_SYMBOL(fre_idr_replace);

void *fre_idr_remove(struct idr *idr, unsigned long id)
{
	return idr_remove(idr, id);
}
EXPORT_SYMBOL(fre_idr_remove);

void *fre_idr_find(const struct idr *idr, unsigned long id)
{
	return idr_find(idr, id);
}
EXPORT_SYMBOL(fre_idr_find);

int fre_idr_match_ids(struct idr *idr, unsigned int id_mask)
{
	void *node;
	int id = 0;
	int count = 0;

	node = idr_get_next(idr, &id);
	while (node) {
		if ((id & 0xf000000) == id_mask) {
			pr_err("FRE:fre_idr_match_ids:idr=%p, id_mask=%lu, id=0x%x, node=%p\n",
					idr, id_mask, id, node);
			count++;
		}
		id++;
		node = idr_get_next(idr, &id);
	}

	return count;
}
EXPORT_SYMBOL(fre_idr_match_ids);

unsigned long long fre_get_time(int preempt)
{
	unsigned long long time;

	if (preempt >= 1) {
		preempt_disable();
		time = sched_clock();
		preempt_enable();
		return time;
	}

	return sched_clock();
}
EXPORT_SYMBOL(fre_get_time);

void fre_put_task_struct(struct task_struct *task, int unlock)
{
	put_task_struct(task);
	if (unlock)
		rcu_read_unlock();
}
EXPORT_SYMBOL(fre_put_task_struct);

void fre_get_task_struct(struct task_struct *task, int lock)
{
	if (lock) {
		rcu_read_lock();
		get_task_struct(task);
		return;
	}

	get_task_struct(task);
}
EXPORT_SYMBOL(fre_get_task_struct);

struct task_struct *fre_get_task_struct_by_vpid(pid_t vpid, int lock)
{
	struct task_struct *task;

	rcu_read_lock();
	task = find_task_by_vpid(vpid);
	if (!task)
		goto unlock;

	get_task_struct(task);
	if (lock)
		return task;

unlock:
	rcu_read_unlock();
	return task;
}
EXPORT_SYMBOL(fre_get_task_struct_by_vpid);

uid_t fre_get_task_uid(struct task_struct *task)
{
	uid_t uid;

	rcu_read_lock();
	uid = __task_cred(task)->uid.val;
	rcu_read_unlock();

	return uid;
}
EXPORT_SYMBOL(fre_get_task_uid);
