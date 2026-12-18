/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _TRAN_SALETOOL_H_
#define _TRAN_SALETOOL_H_

struct charger_manager;

extern int saletool_old_input_current;
extern int saletool_old_charging_current;
extern int saletool_new_input_current;
extern int saletool_new_charging_current;

void saletool_fg_accumulative(int coulomb);
void saletool_fault_analysis(struct charger_manager *info, int vbus);

#endif /* _TRAN_SALETOOL_H_ */
