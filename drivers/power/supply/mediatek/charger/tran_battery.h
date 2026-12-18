/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _TRAN_BATTERY_H_
#define _TRAN_BATTERY_H_

#include <linux/types.h>

struct charger_device;

extern int tran_Q_diff;
extern int tran_force_current_ma;
extern unsigned int tran_bat_temp;
extern int jeita_t2_to_t3_chg_cur;
extern bool pcb_thermal_store_ok;
extern int pcb_debug_temp_step_one;
extern int pcb_debug_cur_step_one;
extern int pcb_debug_temp_step_two;
extern int pcb_debug_cur_step_two;
extern int pcb_debug_min_chg_cur;

#ifdef CONFIG_TRAN_CHARGER_AGING_SUPPORT
extern int tran_is_aging_mode;
void tran_ctl_aging_capacity(struct charger_device *chg_dev, bool enable);
#endif

u8 tran_get_otg_state(void);

#endif /* _TRAN_BATTERY_H_ */
