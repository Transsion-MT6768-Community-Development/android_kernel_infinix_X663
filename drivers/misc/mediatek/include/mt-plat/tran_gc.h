/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _MT_PLAT_TRAN_GC_H
#define _MT_PLAT_TRAN_GC_H

#include <linux/types.h>

struct srcu_notifier_head;

struct tran_gc_operation {
	u8 lifetime_typ_a;
	u8 lifetime_typ_b;
	char product_name[8];
	u8 reserved0[16];
	u8 reserved1[6];
	int (*get_defrag_status)(void);
	u8 reserved2[24];
};

extern struct tran_gc_operation g_tran_gc_operation;
extern u8 g_tran_gc_flag[4];
extern int fb_on_atomic;
extern struct srcu_notifier_head *tran_charge_nf;

extern unsigned int dev_get_max_lifetime(void);
extern int dev_get_fb_on(void);
extern int tran_get_charger_type(void);
extern int tran_app_wakelock_status(void);

#endif /* _MT_PLAT_TRAN_GC_H */
