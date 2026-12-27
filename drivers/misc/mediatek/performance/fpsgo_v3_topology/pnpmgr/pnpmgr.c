/* SPDX-License-Identifier: GPL-2.0 */
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/slab.h>
#include <linux/uaccess.h>
#include <linux/mutex.h>
#include <linux/kobject.h>
#include <linux/sysfs.h>
#include <linux/string.h>
#include <linux/sched.h>
#include <linux/sched/signal.h>
#include <linux/sched/task.h>
#include <linux/oom.h>
#include <linux/cred.h>
#include <linux/rcupdate.h>
#include <linux/err.h>
#include <linux/kdev_t.h>

#include "fstb.h"
#include "fbt_cpu.h"

#define PNP_RING_MASK 0x1ff
#define PNP_RING_CAP 512

struct pnp_ring_hdr {
	int head;
	int tail;
	int mask;
	int entry_size;
	void *entries;
};

struct pnp_proc_entry {
	int pid;
	int tid;
};

struct pnp_fg_entry {
	int pid;
	int second;
	int zero;
	int third;
	char name[0x80];
};

struct pnp_adj_entry {
	int uid;
	int pid;
	int oom_score_adj;
	char zero[0x84];
};

static int pnp_major;
static void *pnp_buf;
static struct class *pnp_class;
static struct cdev pnp_cdev;
static dev_t pnp_dev;

static struct mutex pnp_mutex;

static char pnp_activity[0x80];
static char pnp_usage[0x100];
static int pnp_ime = -1;
/* stock layout: +0x184 reserved int zero */
static int pnp_reserved;
static int pnp_install;
static int pnp_mwn;
static int pnp_boost_enable;
static char pnp_boost_mode[0x80];
static char pnp_mode_ctl[0x80];

/* rings */
static struct pnp_ring_hdr pnp_process_ring;
static char pnp_process_ring_entries[8 * (PNP_RING_CAP + 1)];
static struct pnp_ring_hdr pnp_fgadj_ring;
static char pnp_fgadj_ring_entries[0x90 * (PNP_RING_CAP + 1)];

static struct kobject *pnpmgr_kobj;
static struct kobject *ams_kobj;
static struct kobject *fpsgo_kobj;
static struct kobject *fstb_kobj;
static struct kobject *fbt_kobj;

static struct attribute_group pnp_root_group;
static struct attribute_group pnp_ams_group;
static struct attribute_group pnp_fpsgo_group;
static struct attribute_group pnp_fstb_group;
static struct attribute_group pnp_fbt_group;

/* process ring helpers */
static void pnp_ring_init(struct pnp_ring_hdr *r, int entry_size, void *entries)
{
	r->head = 0;
	r->tail = 0;
	r->mask = PNP_RING_MASK;
	r->entry_size = entry_size;
	r->entries = entries;
}

static int pnp_ring_empty(struct pnp_ring_hdr *r)
{
	return r->head == r->tail;
}

static int pnp_ring_full(struct pnp_ring_hdr *r)
{
	return (unsigned int)(r->head - r->tail) > (unsigned int)r->mask;
}

/* ---- core attrs ---- */
static ssize_t install_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
	return sprintf(buf, "%d", pnp_install);
}
static ssize_t install_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count)
{
	int v = -1;
	sscanf(buf, "%d", &v);
	pnp_install = v;
	sysfs_notify(kobj, NULL, "install");
	return count;
}
static ssize_t mwn_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
	return sprintf(buf, "%d", pnp_mwn);
}
static ssize_t mwn_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count)
{
	int v = -1;
	sscanf(buf, "%d", &v);
	pnp_mwn = v;
	sysfs_notify(kobj, NULL, "mwn");
	return count;
}

/* ---- ams attrs ---- */
static ssize_t activity_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
	if (strlen(pnp_activity) < 3)
		return scnprintf(buf, 0x80, "%s", "default");
	return scnprintf(buf, 0x80, "%s", pnp_activity);
}
static ssize_t activity_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count)
{
	memset(pnp_activity, 0, 0x80);
	strncpy(pnp_activity, buf, 0x7f);
	if (strlen(buf) >= 4)
		sysfs_notify(kobj, NULL, "activity");
	return count;
}
static ssize_t process_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
	return scnprintf(buf, 0x80, "%d,%d", -1, -1);
}
static ssize_t process_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count)
{
	int pid, tid;
	if (sscanf(buf, "%d,%d", &pid, &tid) != 2) {
		printk("\x01" "3[pnpmgr]\n\n\nparam invalid\n");
		return count;
	}
	if (pnp_ring_full(&pnp_process_ring)) {
		printk("\x01" "3[pnpmgr]The Process RING was full\n");
		sysfs_notify(kobj, NULL, "process");
		return count;
	}
	{
		struct pnp_proc_entry *e = (struct pnp_proc_entry *)((char *)pnp_process_ring.entries + (pnp_process_ring.head & pnp_process_ring.mask) * pnp_process_ring.entry_size);
		e->pid = pid;
		e->tid = tid;
		smp_wmb();
		pnp_process_ring.head++;
	}
	sysfs_notify(kobj, NULL, "process");
	return count;
}
static ssize_t process_list_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
	if (pnp_ring_empty(&pnp_process_ring)) {
		return scnprintf(buf, 0x80, "%d,%d", 0, 0);
	}
	{
		struct pnp_proc_entry *e = (struct pnp_proc_entry *)((char *)pnp_process_ring.entries + (pnp_process_ring.tail & pnp_process_ring.mask) * pnp_process_ring.entry_size);
		int pid = e->pid;
		int tid = e->tid;
		smp_wmb();
		pnp_process_ring.tail++;
		return scnprintf(buf, 0x80, "%d,%d", pid, tid);
	}
}
static ssize_t process_list_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count)
{
	return count;
}
static ssize_t adj_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
	if (pnp_ring_empty(&pnp_fgadj_ring)) {
		return scnprintf(buf, 0x80, "%d,%d,%d", 0, 0, 0);
	}
	{
		struct pnp_adj_entry *e = (struct pnp_adj_entry *)((char *)pnp_fgadj_ring.entries + (pnp_fgadj_ring.tail & pnp_fgadj_ring.mask) * pnp_fgadj_ring.entry_size);
		int uid = e->uid;
		int pid = e->pid;
		int oom = e->oom_score_adj;
		smp_wmb();
		pnp_fgadj_ring.tail++;
		return scnprintf(buf, 0x80, "%d,%d,%d", uid, pid, oom);
	}
}
static ssize_t adj_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count)
{
	if (strncmp(buf, "notify", 6) == 0) {
		sysfs_notify(kobj, NULL, "adj");
		return count;
	}
	rcu_read_lock();
	{
		struct task_struct *p;
		for_each_process(p) {
			struct task_struct *t;
			if (p->flags & PF_KTHREAD) continue;
			t = find_lock_task_mm(p);
			if (!t) continue;
			if (t->signal->oom_score_adj < 0) {
				task_unlock(t);
				continue;
			}
			if (t->cred->uid.val < 10001) {
				task_unlock(t);
				continue;
			}
			if (pnp_ring_full(&pnp_fgadj_ring)) {
				task_unlock(t);
				continue;
			}
			{
				struct pnp_adj_entry *e = (struct pnp_adj_entry *)((char *)pnp_fgadj_ring.entries + (pnp_fgadj_ring.head & pnp_fgadj_ring.mask) * pnp_fgadj_ring.entry_size);
				memset(e, 0, sizeof(*e));
				e->uid = t->cred->uid.val;
				e->pid = t->pid;
				e->oom_score_adj = t->signal->oom_score_adj;
				smp_wmb();
				pnp_fgadj_ring.head++;
			}
			task_unlock(t);
		}
	}
	rcu_read_unlock();
	return count;
}
static ssize_t foreground_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
	return scnprintf(buf, 0x80, "%d,%d,%d,%s", -1, -1, -1, "default");
}
static ssize_t foreground_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count)
{
	int pid, second, third;
	char name[0x80];
	if (sscanf(buf, "%d,%d,%d,%s", &pid, &second, &third, name) != 4) {
		printk("\x01" "3[pnpmgr]\n\n\nparam invalid\n");
		return count;
	}
	if (pid < 1 || second <= 0) {
		printk("\x01" "3[pnpmgr]\n\n\nparam invalid\n");
		return count;
	}
	if (pnp_ring_full(&pnp_fgadj_ring)) {
		printk("\x01" "3[pnpmgr]The Process RING was full\n");
		sysfs_notify(kobj, NULL, "foreground");
		return count;
	}
	{
		struct pnp_fg_entry *e = (struct pnp_fg_entry *)((char *)pnp_fgadj_ring.entries + (pnp_fgadj_ring.head & pnp_fgadj_ring.mask) * pnp_fgadj_ring.entry_size);
		memset(e, 0, sizeof(*e));
		e->pid = pid;
		e->second = second;
		e->zero = 0;
		e->third = third;
		strncpy(e->name, name, 0x7f);
		smp_wmb();
		pnp_fgadj_ring.head++;
	}
	sysfs_notify(kobj, NULL, "foreground");
	return count;
}
static ssize_t foreground_list_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
	if (pnp_ring_empty(&pnp_fgadj_ring)) {
		return scnprintf(buf, 0x80, "%d,%d,%d,%s", 0, 0, 0, "default");
	}
	{
		struct pnp_fg_entry e;
		struct pnp_fg_entry *src = (struct pnp_fg_entry *)((char *)pnp_fgadj_ring.entries + (pnp_fgadj_ring.tail & pnp_fgadj_ring.mask) * pnp_fgadj_ring.entry_size);
		memcpy(&e, src, sizeof(e));
		smp_wmb();
		pnp_fgadj_ring.tail++;
		return scnprintf(buf, 0x80, "%d,%d,%d,%s", e.pid, e.second, e.third, e.name);
	}
}
static ssize_t foreground_list_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count)
{
	return count;
}
static ssize_t usage_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
	return scnprintf(buf, 0x100, "%s", pnp_usage);
}
static ssize_t usage_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count)
{
	memset(pnp_usage, 0, 0x100);
	strncpy(pnp_usage, buf, 0xff);
	sysfs_notify(kobj, NULL, "usage");
	return count;
}
static ssize_t ime_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
	return sprintf(buf, "%d", pnp_ime);
}
static ssize_t ime_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count)
{
	int v = -1;
	sscanf(buf, "%d", &v);
	pnp_ime = v;
	sysfs_notify(kobj, NULL, "ime");
	return count;
}
static ssize_t mode_ctl_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
	if (strlen(pnp_mode_ctl) == 0) {
		memcpy(buf, "INAVLID", 8);
		return 7;
	}
	{
		int len = strlen(pnp_mode_ctl);
		memcpy(buf, pnp_mode_ctl, len + 1);
		return len;
	}
}
static ssize_t mode_ctl_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count)
{
	sscanf(buf, "%s", pnp_mode_ctl);
	sysfs_notify(kobj, NULL, "mode_ctl");
	return count;
}

/* ---- fpsgo attrs ---- */
static ssize_t boost_enable_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
	return sprintf(buf, "%d", pnp_boost_enable);
}
static ssize_t boost_enable_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count)
{
	int v = -1;
	sscanf(buf, "%d", &v);
	pnp_boost_enable = v;
	sysfs_notify(kobj, NULL, "boost_enable");
	return count;
}
static ssize_t boost_mode_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
	if (pnp_boost_enable < 1) {
		return scnprintf(buf, 0x80, "%s", "default_activity,default_mode\n");
	}
	if (strlen(pnp_boost_mode) == 0) {
		return scnprintf(buf, 0x80, "%s", "default_activity,default_mode");
	}
	return scnprintf(buf, 0x80, "%s", pnp_boost_mode);
}
static ssize_t boost_mode_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count)
{
	if (pnp_boost_enable < 1)
		return count;
	memset(pnp_boost_mode, 0, 0x80);
	if (buf && strlen(buf) <= 0x7f)
		sscanf(buf, "%s", pnp_boost_mode);
	if (strlen(pnp_boost_mode) == 0) {
		memset(pnp_boost_mode, 0, 0x80);
		return count;
	}
	sysfs_notify(kobj, NULL, "boost_mode");
	pnp_fbt_cpu_set_boost_mode(pnp_boost_mode, count);
	return count;
}
static ssize_t usrscn_conf_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
	memcpy(buf, "disabled\n", 9);
	return 9;
}
static ssize_t usrscn_conf_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count)
{
	return count;
}
static ssize_t usrscn_notify_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
	memcpy(buf, "disabled\n", 9);
	return 9;
}
static ssize_t usrscn_notify_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count)
{
	return count;
}

/* ---- fstb wrappers ---- */
#define FSTB_SIMPLE_SHOW(name, getter, defstr, deflen) \
static ssize_t name##_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf) { \
	int be = pnp_boost_enable; \
	if (be < 1) { memcpy(buf, defstr, deflen); return deflen; } \
	return getter(buf); \
}
/* We instead implement per-attr to match exact defaults */
static ssize_t fstb_soft_level_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
	if (pnp_boost_enable < 1) { memcpy(buf, "1 120-10", 8); return 8; }
	return pnp_fstb_get_soft_level(buf);
}
static ssize_t fstb_soft_level_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count)
{
	if (pnp_boost_enable < 1) return count;
	if (pnp_fstb_set_soft_level(buf, count) < 0)
		printk("\x01" "3[pnpmgr]%s: set fpsgo fstb_soft_level failed, ret=%d\n", "fstb_soft_level_store", -1);
	return count;
}
static ssize_t fstb_fps_list_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
	if (pnp_boost_enable < 1) { memcpy(buf, "default 0", 9); return 9; }
	return pnp_fstb_get_fps_list(buf);
}
static ssize_t fstb_fps_list_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count)
{
	if (pnp_boost_enable < 1) return count;
	if (pnp_fstb_set_fps_list(buf, count) < 0)
		printk("\x01" "3[pnpmgr]%s: set fpsgo fstb_fps_list failed, ret=%d\n", "fstb_fps_list_store", -1);
	return count;
}
static ssize_t margin_mode_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
	if (pnp_boost_enable < 1) { buf[0]='-';buf[1]='1';buf[2]=0; return 2; }
	return pnp_fstb_get_margin_mode(buf);
}
static ssize_t margin_mode_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count)
{
	if (pnp_boost_enable < 1) return count;
	if (pnp_fstb_set_margin_mode(buf, count) < 0)
		printk("\x01" "3[pnpmgr]%s: set fpsgo margin_mode failed, ret=%d\n", "margin_mode_store", -1);
	return count;
}
static ssize_t margin_mode_dbnc_a_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
	if (pnp_boost_enable < 1) { buf[0]='-';buf[1]='1';buf[2]=0; return 2; }
	return pnp_fstb_get_margin_mode_dbnc_a(buf);
}
static ssize_t margin_mode_dbnc_a_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count)
{
	if (pnp_boost_enable < 1) return count;
	if (pnp_fstb_set_margin_mode_dbnc_a(buf, count) < 0)
		printk("\x01" "3[pnpmgr]%s: set fpsgo margin_mode_dbnc_a failed, ret=%d\n", "margin_mode_dbnc_a_store", -1);
	return count;
}
static ssize_t margin_mode_dbnc_b_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
	if (pnp_boost_enable < 1) { buf[0]='-';buf[1]='1';buf[2]=0; return 2; }
	return pnp_fstb_get_margin_mode_dbnc_b(buf);
}
static ssize_t margin_mode_dbnc_b_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count)
{
	if (pnp_boost_enable < 1) return count;
	if (pnp_fstb_set_margin_mode_dbnc_b(buf, count) < 0)
		printk("\x01" "3[pnpmgr]%s: set fpsgo margin_mode_dbnc_b failed, ret=%d\n", "margin_mode_dbnc_b_store", -1);
	return count;
}
static ssize_t fstb_tune_error_threshold_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
	if (pnp_boost_enable < 1) { buf[0]='-';buf[1]='1';buf[2]=0; return 2; }
	return pnp_fstb_get_tune_error_threshold(buf);
}
static ssize_t fstb_tune_error_threshold_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count)
{
	if (pnp_boost_enable < 1) return count;
	if (pnp_fstb_set_tune_error_threshold(buf, count) < 0)
		printk("\x01" "3[pnpmgr]%s: set fpsgo fstb_tune_error_threshold failed, ret=%d\n", "fstb_tune_error_threshold_store", -1);
	return count;
}
static ssize_t fstb_tune_quantile_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
	if (pnp_boost_enable < 1) { buf[0]='-';buf[1]='1';buf[2]=0; return 2; }
	return pnp_fstb_get_tune_quantile(buf);
}
static ssize_t fstb_tune_quantile_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count)
{
	if (pnp_boost_enable < 1) return count;
	if (pnp_fstb_set_tune_quantile(buf, count) < 0)
		printk("\x01" "3[pnpmgr]%s: set fpsgo fstb_tune_quantile failed, ret=%d\n", "fstb_tune_quantile_store", -1);
	return count;
}
static ssize_t fstb_fix_fps_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
	char tmp[8];
	if (pnp_boost_enable < 1) { buf[0]='0';buf[1]=0; return 1; }
	memset(tmp, 0, 8);
	pnp_fstb_get_fix_fps(tmp);
	{
		int len = strlen(tmp);
		memcpy(buf, tmp, len + 1);
		return len;
	}
}
static ssize_t fstb_fix_fps_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count)
{
	char tmp[8];
	int be;
	if (pnp_boost_enable < 1) return count;
	memset(tmp, 0, 8);
	tmp[0]='0';
	sscanf(buf, "%s", tmp);
	be = pnp_boost_enable;
	if (be >= 1 && strlen(tmp) >= 0) {
		if (pnp_fstb_set_fix_fps(tmp, strlen(tmp)+1) < 0)
			printk("\x01" "3[pnpmgr]%s: set fpsgo fstb_fix_target_fps_store failed, ret=%d\n", "fstb_fix_fps_store", -1);
	}
	return count;
}
static ssize_t fstb_fix_fps_comm_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
	char tmp[32];
	if (pnp_boost_enable < 1) { memcpy(buf, "null", 4); buf[4]=0; return 4; }
	memset(tmp, 0, 32);
	pnp_fstb_get_fix_fps_comm(tmp);
	{
		int len = strlen(tmp);
		memcpy(buf, tmp, len + 1);
		return len;
	}
}
static ssize_t fstb_fix_fps_comm_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count)
{
	char tmp[32];
	int be;
	if (pnp_boost_enable < 1) return count;
	memset(tmp, 0, 32);
	memcpy(tmp, "null", 4);
	sscanf(buf, "%s", tmp);
	be = pnp_boost_enable;
	if (be >= 1 && strlen(tmp) >= 4) {
		if (pnp_fstb_set_fix_fps_comm(tmp, strlen(tmp)+1) < 0)
			printk("\x01" "3[pnpmgr]%s: set fpsgo fstb_fix_target_fps_store failed, ret=%d\n", "fstb_fix_fps_comm_store", -1);
	}
	return count;
}

/* fbt simple wrappers: get returns int via buf; store check boost and call setter; log on fail */
#define FBT_SIMPLE(name, getter, setter, opname) \
static ssize_t name##_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf) { \
	if (pnp_boost_enable < 1) { buf[0]='-';buf[1]='1';buf[2]=0; return 2; } \
	return getter(buf); \
} \
static ssize_t name##_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count) { \
	if (pnp_boost_enable < 1) return count; \
	if (setter(buf, count) < 0) \
		printk("\x01" "3[pnpmgr]%s: set fpsgo " opname " failed, ret=%d\n", #name "_store", -1); \
	return count; \
}

FBT_SIMPLE(adjust_loading, pnp_fbt_cpu_get_adjust_loading, pnp_fbt_cpu_set_adjust_loading, "adjust_loading")
FBT_SIMPLE(loading_th, pnp_fbt_cpu_get_loading_th, pnp_fbt_cpu_set_loading_th, "loading_th")
FBT_SIMPLE(light_loading_policy, pnp_fbt_cpu_get_llf_policy, pnp_fbt_cpu_set_llf_policy, "llf_policy")
FBT_SIMPLE(bhr, pnp_fbt_cpu_get_bhr, pnp_fbt_cpu_set_bhr, "bhr")
FBT_SIMPLE(bhr_opp, pnp_fbt_cpu_get_bhr_opp, pnp_fbt_cpu_set_bhr_opp, "bhr_opp")
FBT_SIMPLE(floor_bound, pnp_fbt_cpu_get_floor_bound, pnp_fbt_cpu_set_floor_bound, "floor_bound")
FBT_SIMPLE(floor_opp, pnp_fbt_cpu_get_floor_opp, pnp_fbt_cpu_set_floor_opp, "floor_opp")
FBT_SIMPLE(kmin, pnp_fbt_cpu_get_floor_kmin, pnp_fbt_cpu_set_floor_kmin, "kmin")
FBT_SIMPLE(variance, pnp_fbt_cpu_get_variance, pnp_fbt_cpu_set_variance, "variance")
FBT_SIMPLE(ultra_rescue, pnp_fbt_cpu_get_ultra_rescue, pnp_fbt_cpu_set_ultra_rescue, "ultra_rescue")
FBT_SIMPLE(rescue_percent, pnp_fbt_cpu_get_rescue_percent, pnp_fbt_cpu_set_rescue_percent, "rescue_percent")
FBT_SIMPLE(min_rescue_percent, pnp_fbt_cpu_get_min_rescue_percent, pnp_fbt_cpu_set_min_rescue_percent, "min_rescue_percent")
FBT_SIMPLE(short_rescue_ns, pnp_fbt_cpu_get_short_rescue_ns, pnp_fbt_cpu_set_short_rescue_ns, "short_rescue_ns")
FBT_SIMPLE(rescue_enhance_f, pnp_fbt_cpu_get_rescue_enhance_f, pnp_fbt_cpu_set_rescue_enhance_f, "rescue_enhance_f")
FBT_SIMPLE(rescue_opp_c, pnp_fbt_cpu_get_rescue_opp_c, pnp_fbt_cpu_set_rescue_opp_c, "rescue_opp_c")
FBT_SIMPLE(rescue_opp_f, pnp_fbt_cpu_get_rescue_opp_f, pnp_fbt_cpu_set_rescue_opp_f, "rescue_opp_f")
FBT_SIMPLE(deqtime_bound, pnp_fbt_cpu_get_deqtime_bound, pnp_fbt_cpu_set_deqtime_bound, "deqtime_bound")
FBT_SIMPLE(dyn_tgt_time_en, pnp_fbt_cpu_get_tgt_time_en, pnp_fbt_cpu_set_tgt_time_en, "dyn_tgt_time_en")
FBT_SIMPLE(dyn_tgt_time_offset_a, pnp_fbt_cpu_get_tgt_time_offset_a, pnp_fbt_cpu_set_tgt_time_offset_a, "dyn_tgt_time_offset_a")
FBT_SIMPLE(dyn_tgt_time_offset_b, pnp_fbt_cpu_get_tgt_time_offset_b, pnp_fbt_cpu_set_tgt_time_offset_b, "dyn_tgt_time_offset_b")
FBT_SIMPLE(forecast_resuce_en, pnp_fbt_cpu_get_forecast_resuce_en, pnp_fbt_cpu_set_forecast_resuce_en, "forecast_resuce_en")

static ssize_t forecast_resuce_list_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
	if (pnp_boost_enable < 1) { buf[0]='-';buf[1]='1';buf[2]=0; return 2; }
	pnp_fbt_cpu_get_forecast_resuce_list(buf);
	return strlen(buf);
}
static ssize_t forecast_resuce_list_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count)
{
	if (pnp_boost_enable < 1) return count;
	if (pnp_fbt_cpu_set_forecast_resuce_list(buf, count) < 0)
		printk("\x01" "3[pnpmgr]%s: set fpsgo forecast_resuce_list failed, ret=%d\n", "forecast_resuce_list_store", -1);
	return count;
}
static ssize_t fre_db_cmd_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
	if (pnp_boost_enable < 1) { buf[0]='-';buf[1]='1';buf[2]=0; return 2; }
	return pnp_fre_get_db_cmd(buf);
}
static ssize_t fre_db_cmd_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count)
{
	if (pnp_boost_enable < 1) return count;
	if (pnp_fre_set_db_cmd(buf, count) < 0)
		printk("\x01" "3[pnpmgr]%s: set fpsgo fre_db_node_cmd failed, ret=%d\n", "fre_db_cmd_store", -1);
	return count;
}
static ssize_t fre_db_status_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
	if (pnp_boost_enable < 1) { buf[0]='-';buf[1]='1';buf[2]=0; return 2; }
	return pnp_fre_get_db_status(buf);
}
static ssize_t fre_db_status_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count)
{
	if (pnp_boost_enable < 1) return count;
	if (pnp_fre_set_db_status(buf, count) < 0)
		printk("\x01" "3[pnpmgr]%s: set fpsgo fre_db_status failed, ret=%d\n", "fre_db_status_store", -1);
	return count;
}

/* ---- ioctl ---- */
static long pnp_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
	if ((cmd & 0xff00) != 0x6b00)
		return -EINVAL;
	if (cmd != 0xc0046b1a)
		return 0;
	mutex_lock(&pnp_mutex);
	{
		int target_pid;
		unsigned int count = 0;
		if (copy_from_user(pnp_buf, (void __user *)arg, 4)) {
			/* zero-pad tail */
		}
		target_pid = *(int *)pnp_buf;
		/* Actually copy_from_user may be short; zero pad */
		memset(pnp_buf + 4, 0, 0x800 - 4);
		rcu_read_lock();
		{
			struct task_struct *p;
			for_each_process(p) {
				struct task_struct *t;
				if (p->flags & PF_KTHREAD) continue;
				if (p->pid != target_pid) continue;
				for_each_thread(p, t) {
					if (count > 0x1fe) break;
					((int *)pnp_buf)[count++] = t->pid;
				}
				break;
			}
		}
		rcu_read_unlock();
		((int *)pnp_buf)[count] = 0;
		if (copy_to_user((void __user *)arg, pnp_buf, count * 4)) {
			mutex_unlock(&pnp_mutex);
			return -EFAULT;
		}
	}
	mutex_unlock(&pnp_mutex);
	return 0;
}

static const struct file_operations pnp_fops = {
	.owner = THIS_MODULE,
	.unlocked_ioctl = pnp_ioctl,
};

/* ---- kobj attrs ---- */
#define ATTR(name) __ATTR(name, 0644, name##_show, name##_store)

static struct kobj_attribute install_attr = ATTR(install);
static struct kobj_attribute mwn_attr = ATTR(mwn);

static struct kobj_attribute activity_attr = ATTR(activity);
static struct kobj_attribute process_attr = ATTR(process);
static struct kobj_attribute process_list_attr = ATTR(process_list);
static struct kobj_attribute adj_attr = ATTR(adj);
static struct kobj_attribute foreground_attr = ATTR(foreground);
static struct kobj_attribute foreground_list_attr = ATTR(foreground_list);
static struct kobj_attribute usage_attr = ATTR(usage);
static struct kobj_attribute ime_attr = ATTR(ime);
static struct kobj_attribute mode_ctl_attr = ATTR(mode_ctl);

static struct kobj_attribute boost_enable_attr = ATTR(boost_enable);
static struct kobj_attribute boost_mode_attr = ATTR(boost_mode);
static struct kobj_attribute usrscn_conf_attr = ATTR(usrscn_conf);
static struct kobj_attribute usrscn_notify_attr = ATTR(usrscn_notify);

static struct kobj_attribute fstb_soft_level_attr = ATTR(fstb_soft_level);
static struct kobj_attribute fstb_fps_list_attr = ATTR(fstb_fps_list);
static struct kobj_attribute margin_mode_attr = ATTR(margin_mode);
static struct kobj_attribute margin_mode_dbnc_a_attr = ATTR(margin_mode_dbnc_a);
static struct kobj_attribute margin_mode_dbnc_b_attr = ATTR(margin_mode_dbnc_b);
static struct kobj_attribute fstb_tune_error_threshold_attr = ATTR(fstb_tune_error_threshold);
static struct kobj_attribute fstb_tune_quantile_attr = ATTR(fstb_tune_quantile);
static struct kobj_attribute fstb_fix_fps_attr = ATTR(fstb_fix_fps);
static struct kobj_attribute fstb_fix_fps_comm_attr = ATTR(fstb_fix_fps_comm);

static struct kobj_attribute adjust_loading_attr = ATTR(adjust_loading);
static struct kobj_attribute loading_th_attr = ATTR(loading_th);
static struct kobj_attribute light_loading_policy_attr = ATTR(light_loading_policy);
static struct kobj_attribute bhr_attr = ATTR(bhr);
static struct kobj_attribute bhr_opp_attr = ATTR(bhr_opp);
static struct kobj_attribute floor_bound_attr = ATTR(floor_bound);
static struct kobj_attribute floor_opp_attr = ATTR(floor_opp);
static struct kobj_attribute kmin_attr = ATTR(kmin);
static struct kobj_attribute variance_attr = ATTR(variance);
static struct kobj_attribute ultra_rescue_attr = ATTR(ultra_rescue);
static struct kobj_attribute rescue_percent_attr = ATTR(rescue_percent);
static struct kobj_attribute min_rescue_percent_attr = ATTR(min_rescue_percent);
static struct kobj_attribute short_rescue_ns_attr = ATTR(short_rescue_ns);
static struct kobj_attribute rescue_enhance_f_attr = ATTR(rescue_enhance_f);
static struct kobj_attribute rescue_opp_c_attr = ATTR(rescue_opp_c);
static struct kobj_attribute rescue_opp_f_attr = ATTR(rescue_opp_f);
static struct kobj_attribute deqtime_bound_attr = ATTR(deqtime_bound);
static struct kobj_attribute dyn_tgt_time_en_attr = ATTR(dyn_tgt_time_en);
static struct kobj_attribute dyn_tgt_time_offset_a_attr = ATTR(dyn_tgt_time_offset_a);
static struct kobj_attribute dyn_tgt_time_offset_b_attr = ATTR(dyn_tgt_time_offset_b);
static struct kobj_attribute forecast_resuce_en_attr = ATTR(forecast_resuce_en);
static struct kobj_attribute forecast_resuce_list_attr = ATTR(forecast_resuce_list);
static struct kobj_attribute fre_db_cmd_attr = ATTR(fre_db_cmd);
static struct kobj_attribute fre_db_status_attr = ATTR(fre_db_status);

/* attr arrays */
static struct attribute *pnp_root_attrs[] = {
	&install_attr.attr, &mwn_attr.attr, NULL,
};
static struct attribute *pnp_ams_attrs[] = {
	&activity_attr.attr, &process_attr.attr, &process_list_attr.attr, &adj_attr.attr,
	&foreground_attr.attr, &foreground_list_attr.attr, &usage_attr.attr, &ime_attr.attr,
	&mode_ctl_attr.attr, NULL,
};
static struct attribute *pnp_fpsgo_attrs[] = {
	&boost_enable_attr.attr, &boost_mode_attr.attr, &usrscn_conf_attr.attr, &usrscn_notify_attr.attr, NULL,
};
static struct attribute *pnp_fstb_attrs[] = {
	&fstb_soft_level_attr.attr, &fstb_fps_list_attr.attr, &margin_mode_attr.attr,
	&margin_mode_dbnc_a_attr.attr, &margin_mode_dbnc_b_attr.attr,
	&fstb_tune_error_threshold_attr.attr, &fstb_tune_quantile_attr.attr,
	&fstb_fix_fps_attr.attr, &fstb_fix_fps_comm_attr.attr, NULL,
};
static struct attribute *pnp_fbt_attrs[] = {
	&adjust_loading_attr.attr, &loading_th_attr.attr, &light_loading_policy_attr.attr,
	&bhr_attr.attr, &bhr_opp_attr.attr, &floor_bound_attr.attr, &floor_opp_attr.attr,
	&kmin_attr.attr, &variance_attr.attr, &ultra_rescue_attr.attr, &rescue_percent_attr.attr,
	&min_rescue_percent_attr.attr, &short_rescue_ns_attr.attr, &rescue_enhance_f_attr.attr,
	&rescue_opp_c_attr.attr, &rescue_opp_f_attr.attr, &deqtime_bound_attr.attr,
	&dyn_tgt_time_en_attr.attr, &dyn_tgt_time_offset_a_attr.attr, &dyn_tgt_time_offset_b_attr.attr,
	&forecast_resuce_en_attr.attr, &forecast_resuce_list_attr.attr, &fre_db_cmd_attr.attr,
	&fre_db_status_attr.attr, NULL,
};

static int __init pnpmgr_init(void)
{
	int ret;
	struct kobject *root = power_kobj;

	memset(pnp_activity, 0, sizeof(pnp_activity));
	memset(pnp_usage, 0, sizeof(pnp_usage));
	strncpy(pnp_activity, "default", 0x7f);
	strncpy(pnp_usage, "-1", 0xff);
	strncpy(pnp_boost_mode, "0", 0x7f);
	pnp_ime = -1;
	pnp_reserved = 0;

	pnp_ring_init(&pnp_process_ring, 8, pnp_process_ring_entries);
	pnp_ring_init(&pnp_fgadj_ring, 0x90, pnp_fgadj_ring_entries);

	mutex_init(&pnp_mutex);

	/* char dev */
	ret = alloc_chrdev_region(&pnp_dev, 0, 1, "pnpmgr");
	pnp_major = MAJOR(pnp_dev);
	if (ret >= 0) {
		cdev_init(&pnp_cdev, &pnp_fops);
		pnp_cdev.owner = THIS_MODULE;
		pnp_cdev.ops = &pnp_fops;
		if (cdev_add(&pnp_cdev, pnp_dev, 1) < 0) {
			unregister_chrdev_region(pnp_dev, 1);
		} else {
			pnp_class = class_create(THIS_MODULE, "pnpmgr");
			if (!IS_ERR(pnp_class)) {
				device_create(pnp_class, NULL, MKDEV(pnp_major, 0), NULL, "%s", "pnpmgr");
			}
		}
	}
	/* kmalloc pnp_buf */
	pnp_buf = kmalloc(0x800, GFP_KERNEL);

	/* kobjects */
	pnpmgr_kobj = kobject_create_and_add("pnpmgr", root);
	if (!pnpmgr_kobj) {
		printk("\x01" "3[pnpmgr]%s: can't create pnpmgr_kobj\n", "pnpmgr_init");
		/* cleanup none */
		return -ENOMEM;
	}
	ams_kobj = kobject_create_and_add("ams", pnpmgr_kobj);
	if (!ams_kobj) {
		printk("\x01" "3[pnpmgr]%s: can't create ams_kobj\n", "pnpmgr_init");
		goto fail_kobj;
	}
	fpsgo_kobj = kobject_create_and_add("fpsgo_boost", pnpmgr_kobj);
	if (!fpsgo_kobj) {
		printk("\x01" "3[pnpmgr]%s: can't create fpsgo_kobj\n", "pnpmgr_init");
		goto fail_kobj;
	}
	fstb_kobj = kobject_create_and_add("fstb", fpsgo_kobj);
	if (!fstb_kobj) {
		printk("\x01" "3[pnpmgr]%s: can't create fstb_kobj\n", "pnpmgr_init");
		goto fail_kobj;
	}
	fbt_kobj = kobject_create_and_add("fbt", fpsgo_kobj);
	if (!fbt_kobj) {
		printk("\x01" "3[pnpmgr]%s: can't create fbt_kobj\n", "pnpmgr_init");
		goto fail_kobj;
	}

	/* groups */
	pnp_root_group.attrs = pnp_root_attrs;
	pnp_ams_group.attrs = pnp_ams_attrs;
	pnp_fpsgo_group.attrs = pnp_fpsgo_attrs;
	pnp_fstb_group.attrs = pnp_fstb_attrs;
	pnp_fbt_group.attrs = pnp_fbt_attrs;

	if (sysfs_create_group(pnpmgr_kobj, &pnp_root_group)) {
		printk("\x01" "3[pnpmgr]%s: can't create pnpmgr sysfs group\n", "pnpmgr_init");
		goto fail_group_root;
	}
	if (sysfs_create_group(ams_kobj, &pnp_ams_group)) {
		printk("\x01" "3[pnpmgr]%s: can't create ams sysfs group\n", "pnpmgr_init");
		goto fail_group_ams;
	}
	if (sysfs_create_group(fpsgo_kobj, &pnp_fpsgo_group)) {
		printk("\x01" "3[pnpmgr]%s: can't create fpsgo sysfs group\n", "pnpmgr_init");
		goto fail_group_fpsgo;
	}
	if (sysfs_create_group(fstb_kobj, &pnp_fstb_group)) {
		printk("\x01" "3[pnpmgr]%s: can't create fstb sysfs group\n", "pnpmgr_init");
		goto fail_group_fstb;
	}
	if (sysfs_create_group(fbt_kobj, &pnp_fbt_group)) {
		printk("\x01" "3[pnpmgr]%s: can't create fbt sysfs group\n", "pnpmgr_init");
		goto fail_group_fbt;
	}

	return 0;

fail_group_fbt:
	sysfs_remove_group(fstb_kobj, &pnp_fstb_group);
fail_group_fstb:
	sysfs_remove_group(fpsgo_kobj, &pnp_fpsgo_group);
fail_group_fpsgo:
	sysfs_remove_group(ams_kobj, &pnp_ams_group);
fail_group_ams:
	sysfs_remove_group(pnpmgr_kobj, &pnp_root_group);
fail_group_root:
	/* kobject_del all five */
	kobject_del(fbt_kobj);
	kobject_del(fstb_kobj);
	kobject_del(fpsgo_kobj);
	kobject_del(ams_kobj);
	kobject_del(pnpmgr_kobj);
	return -ENOMEM;

fail_kobj:
	/* print already; del all (NULL-guarded) */
	if (fbt_kobj) kobject_del(fbt_kobj);
	if (fstb_kobj) kobject_del(fstb_kobj);
	if (fpsgo_kobj) kobject_del(fpsgo_kobj);
	if (ams_kobj) kobject_del(ams_kobj);
	if (pnpmgr_kobj) kobject_del(pnpmgr_kobj);
	return -ENOMEM;
}

late_initcall(pnpmgr_init);