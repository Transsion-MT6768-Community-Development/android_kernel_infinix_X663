// SPDX-License-Identifier: GPL-2.0
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/export.h>
#include <linux/string.h>
#include <linux/types.h>
#include <mt-plat/tran_gc.h>
#ifdef CONFIG_F2FS_FS
#include <mt-plat/f2fs_tran.h>
#endif

struct tran_gc_operation g_tran_gc_operation;
EXPORT_SYMBOL(g_tran_gc_operation);

u8 g_tran_gc_flag[4];
EXPORT_SYMBOL(g_tran_gc_flag);

int fb_on_atomic;
EXPORT_SYMBOL(fb_on_atomic);

struct srcu_notifier_head *tran_charge_nf;
EXPORT_SYMBOL(tran_charge_nf);

unsigned int dev_get_max_lifetime(void)
{
	u8 a = g_tran_gc_operation.lifetime_typ_a;
	u8 b = g_tran_gc_operation.lifetime_typ_b;

	return a > b ? a : b;
}
EXPORT_SYMBOL(dev_get_max_lifetime);

int dev_get_fb_on(void)
{
	return fb_on_atomic;
}
EXPORT_SYMBOL(dev_get_fb_on);

static int __init init_tran_gc(void)
{
	printk("tran_gc init\n");

	memset((u8 *)&g_tran_gc_operation + 2, 0, 24);
#ifdef CONFIG_F2FS_FS
	g_tran_gc_operation.get_defrag_status = app_defrag_get_defrag_status;
#endif
	memset((u8 *)&g_tran_gc_operation + 40, 0, 24);
	g_tran_gc_flag[0] = 1;
	g_tran_gc_flag[2] = 1;
	g_tran_gc_flag[3] = 1;

	return 0;
}
device_initcall(init_tran_gc);
