/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _TRAN_AGING_H_
#define _TRAN_AGING_H_

#ifdef CONFIG_TRAN_BATTERY_AGING
extern int aging_plug_times;
extern int tran_Q_diff;
extern int tran_aging_charger_type;

void battery_fg_aging(int temperature, int soc, int coulomb);
#else
static inline void battery_fg_aging(int temperature, int soc, int coulomb)
{
}
#endif

#endif /* _TRAN_AGING_H_ */
