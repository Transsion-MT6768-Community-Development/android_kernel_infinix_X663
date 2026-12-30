// SPDX-License-Identifier: GPL-2.0
/* Stock-compatible Transsion after-sale gauge and charger analysis. */

#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/power_supply.h>
#include <linux/string.h>

#include <mt-plat/mtk_boot_common.h>
#include <mt-plat/tranlog.h>

#include "mtk_charger_intf.h"
#include "tran_aging.h"
#include "tran_saletool.h"

static int saletool_previous_coulomb;
static int saletool_accumulated_coulomb;
static int saletool_charger_type_count;
static int saletool_low_vbus_count;
static int saletool_vdpm_count;
static int saletool_upload_count;
static unsigned int saletool_event_seen[4];
static int saletool_previous_thermal_event;
static int saletool_previous_upload_event;

int saletool_old_input_current;
int saletool_old_charging_current;
int saletool_new_input_current;
int saletool_new_charging_current;

void saletool_fg_accumulative(int coulomb)
{
	char key[32];
	int delta;

	if (get_boot_mode() != 0 && get_boot_mode() != 7)
		return;
	if (aging_plug_times == INT_MAX)
		aging_plug_times = INT_MAX - 1;
	sprintf(key, "fg_addition%d", aging_plug_times);

	delta = saletool_previous_coulomb - coulomb;
	if (delta > 0) {
		saletool_accumulated_coulomb += delta;
		tranlog_setnv_s32(key, delta, 2);
		if (chr_get_debug_level() > 1)
			pr_info("saletool fg addition %d, accumulated %d\n",
				delta, saletool_accumulated_coulomb);
	}
	saletool_previous_coulomb = coulomb;
}

static noinline void tranlog_data_upload(int event)
{
	if (event == 5 || event == 10) {
		if (saletool_previous_thermal_event != saletool_new_input_current) {
			tranlog_local("charge_analysis", "%d", event);
			tranlog_local("charge_thermal", "%d",
				saletool_new_input_current);
			saletool_previous_thermal_event = saletool_new_input_current;
		}
		if (saletool_previous_upload_event != event)
			saletool_previous_upload_event = event;
		return;
	}

	saletool_upload_count++;
	if (saletool_upload_count > 50) {
		saletool_upload_count = 0;
		memset(saletool_event_seen, 0, sizeof(saletool_event_seen));
	}
	if (event < 5 && saletool_event_seen[event - 1] == 0) {
		saletool_event_seen[event - 1] = 1;
		tranlog_local("charge_analysis", "%d", event);
	}
}

static int saletool_analyze_charging_current(struct charger_device *chg_dev)
{
	int ret = 0;
	int i;

	for (i = 0; i < 3; i++) {
		ret = charger_dev_charging_current_analyze(chg_dev);
		if (ret == 1 || ret == -ENOTSUPP)
			break;
	}
	return ret;
}

static int saletool_analyze_input_current(struct charger_device *chg_dev)
{
	int ret = 0;
	int i;

	for (i = 0; i < 3; i++) {
		ret = charger_dev_input_current_analyze(chg_dev);
		if (ret == 1 || ret == -ENOTSUPP)
			break;
	}
	return ret;
}

void saletool_fault_analysis(struct charger_manager *info, int vbus)
{
	int status;

	if (get_boot_mode() != 0 && get_boot_mode() != 7)
		return;

	if (info->chr_type == 3) {
		if (saletool_charger_type_count > 10) {
			saletool_charger_type_count = 0;
			tranlog_data_upload(1);
			return;
		}
		saletool_charger_type_count++;
	} else {
		saletool_charger_type_count = 0;
	}

	if (info->chr_type != 4)
		return;

	if (vbus < 4200) {
		saletool_low_vbus_count++;
		if (saletool_low_vbus_count > 10) {
			saletool_low_vbus_count = 0;
			tranlog_data_upload(2);
			return;
		}
	} else {
		saletool_low_vbus_count = 0;
	}

	status = charger_dev_get_vdpm_status(info->chg1_dev);
	if (status == 1) {
		saletool_vdpm_count++;
		if (saletool_vdpm_count > 9) {
			saletool_vdpm_count = 0;
			tranlog_data_upload(3);
			return;
		}
	} else if (status == 0) {
		saletool_vdpm_count = 0;
	} else if (status != -ENOTSUPP) {
		tranlog_data_upload(4);
		return;
	}

	if (saletool_new_charging_current != 0) {
		status = saletool_analyze_charging_current(info->chg1_dev);
		if (status != 1 && status != -ENOTSUPP) {
			tranlog_data_upload(4);
			return;
		}
	}

	if (saletool_new_input_current != 0) {
		status = saletool_analyze_input_current(info->chg1_dev);
		if (status != 1 && status != -ENOTSUPP) {
			tranlog_data_upload(4);
			return;
		}
	}

	if (saletool_new_charging_current == 0 ||
	    saletool_new_input_current == 0 ||
	    saletool_old_input_current == 0 ||
	    saletool_old_charging_current == 0)
		return;

	if (saletool_old_charging_current <= saletool_new_charging_current &&
	    saletool_old_input_current <= saletool_new_input_current) {
		if (saletool_old_charging_current == saletool_new_charging_current &&
		    saletool_old_input_current == saletool_new_input_current)
			tranlog_data_upload(10);
		return;
	}
	tranlog_data_upload(5);
}
