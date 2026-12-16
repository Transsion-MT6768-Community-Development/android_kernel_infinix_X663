// SPDX-License-Identifier: GPL-2.0
/*
 * Stock X663 TC 3.0 charger algorithm.
 */

#include <linux/delay.h>
#include <linux/errno.h>
#include <linux/mutex.h>
#include <mt-plat/upmu_common.h>
#include "mtk_charger_intf.h"
#include "mtk_charger_init.h"

_Static_assert(sizeof(struct mtk_tc30) == 0x58,
	"stock tc30 state layout");

static int tc30_unexpected_leave_cnt;

/* Unit of the following functions is uV or uA. */
int tc30_get_vbus(void)
{
	return battery_get_vbus() * 1000;
}

int tc30_get_vbat(void)
{
	return pmic_get_battery_voltage() * 1000;
}

int tc30_get_ibat(void)
{
	return battery_get_bat_current() * 100;
}

int tc30_enable_vbus_ovp(struct charger_manager *pinfo, bool enable)
{
	int ret;

	ret = pmic_enable_hw_vbus_ovp(enable);
	if (ret < 0)
		chr_err("%s: failed, ret = %d\n", __func__, ret);
	else
		charger_enable_vbus_ovp(pinfo, enable, true);
	return ret;
}

int tc30_leave(struct charger_manager *pinfo)
{
	int ret;

	ret = mtk_tc30_reset_ta_vchr(pinfo);
	if (ret < 0 || pinfo->tc30.is_connect)
		chr_err("%s: failed, is_connect = %d, ret = %d\n", __func__,
			pinfo->tc30.is_connect, ret);
	else
		tc30_enable_vbus_ovp(pinfo, true);
	return ret;
}

int mtk_tc30_reset_ta_vchr(struct charger_manager *pinfo)
{
	struct mtk_tc30 *tc30 = &pinfo->tc30;
	bool chg2_chip_enabled = false;
	int retry_cnt;
	int ret;

	ret = charger_dev_set_tc30_gpio_enable(pinfo->chg1_dev, false);
	chr_debug("%s: disable TC30 GPIO\n", __func__);
	if (ret < 0) {
		chr_err("%s: failed, ret = %d\n", __func__, ret);
		return ret;
	}
	for (retry_cnt = 0; retry_cnt < 3; retry_cnt++) {
		if (pinfo->chg2_dev) {
			charger_dev_is_chip_enabled(pinfo->chg2_dev,
				&chg2_chip_enabled);
			if (chg2_chip_enabled) {
				charger_dev_enable(pinfo->chg2_dev, false);
				charger_dev_set_eoc_current(pinfo->chg1_dev, 200000);
			}
		}
		if (abs(tc30_get_vbus() - tc30->ta_vchr_org) <= 1000000) {
			tc30->is_connect = false;
			break;
		}
	}
	return ret;
}

int __tc30_set_ta_vchr(struct charger_manager *pinfo)
{
	bool chg2_chip_enabled = false;
	int ret;

	if (pinfo->tc30.is_cable_out_occur) {
		chr_err("%s: failed, cable out\n", __func__);
		return -EIO;
	}
	if (pinfo->chg2_dev) {
		charger_dev_is_chip_enabled(pinfo->chg2_dev, &chg2_chip_enabled);
		if (chg2_chip_enabled)
			charger_dev_enable(pinfo->chg2_dev, false);
	}
	ret = charger_dev_set_tc30_gpio_enable(pinfo->chg1_dev, true);
	if (ret < 0) {
		chr_err("%s: failed, ret = %d\n", __func__, ret);
		return ret;
	}
	msleep(250);
	return 0;
}

int tc30_set_ta_vchr(struct charger_manager *pinfo, u32 chr_volt)
{
	int ret, vchr_before, vchr_after, vchr_delta, chr_type;
	int retry_cnt = 0;

	while (true) {
		vchr_before = tc30_get_vbus();
		ret = __tc30_set_ta_vchr(pinfo);
		vchr_after = tc30_get_vbus();
		vchr_delta = abs(vchr_after - chr_volt);
		if (ret == 0 && vchr_delta < 1000000) {
			chr_info("%s: OK, vchr = (%d, %d), target = %dmV\n",
				__func__, vchr_before / 1000, vchr_after / 1000,
				chr_volt / 1000);
			return 0;
		}
		chr_err("%s: retry = (%d, 2), vchr = (%d, %d), target = %dmV\n",
			__func__, retry_cnt + 1, vchr_before / 1000,
			vchr_after / 1000, chr_volt / 1000);
		if (pinfo->tc30.is_cable_out_occur)
			break;
		chr_type = mt_get_charger_type();
		if (retry_cnt != 0)
			break;
		if (chr_type == CHARGER_UNKNOWN)
			break;
		retry_cnt = 1;
		if (!pinfo->enable_hv_charging)
			break;
	}
	chr_err("%s: failed, vbus_org = %dmV, vbus_after = %dmV, target = %dmV\n",
		__func__, pinfo->tc30.ta_vchr_org / 1000,
		vchr_after / 1000, chr_volt / 1000);
	return -EIO;
}

int tc30_detect_ta(struct charger_manager *pinfo)
{
	struct mtk_tc30 *tc30 = &pinfo->tc30;
	int ret;

	chr_debug("%s: starts\n", __func__);
	ret = tc30_enable_vbus_ovp(pinfo, false);
	if (ret >= 0) {
		ret = tc30_set_ta_vchr(pinfo, tc30->ta_vchr);
		if (ret >= 0) {
			tc30->is_connect = true;
			pinfo->enable_pe_4 = false;
			pinfo->enable_pe_2 = false;
			pinfo->hvdcp20.is_cable_out_occur = false;
			tc30->fast_charging_status = true;
			mtk_chgstat_pump(pinfo);
			chr_info("%s: TC30 detected\n", __func__);
			return ret;
		}
		tc30->to_check_chr_type = false;
	}
	tc30->is_connect = false;
	mtk_tc30_reset_ta_vchr(pinfo);
	chr_info("%s: detect failed\n", __func__);
	tc30_enable_vbus_ovp(pinfo, true);
	chr_err("%s: failed, ret = %d\n", __func__, ret);
	return ret;
}

int tc30_init_ta(struct charger_manager *pinfo)
{
	pinfo->tc30.is_cable_out_occur = false;
	pinfo->tc30.is_connect = false;
	pinfo->tc30.fast_charging_status = false;
	return 0;
}

int mtk_tc30_set_charging_current(struct charger_manager *pinfo,
	unsigned int *ichg, unsigned int *aicr)
{
	if (!pinfo->tc30.is_connect)
		return -1;
	*aicr = 2000000;
	*ichg = pinfo->data.ta_ac_charger_current;
	return 0;
}

static inline int tc30_check_leave_status(struct charger_manager *pinfo)
{
	struct mtk_tc30 *tc30 = &pinfo->tc30;
	int ichg, soc, vbus;
	int ret = 0;

	vbus = tc30_get_vbus();
	if (abs(vbus - tc30->ta_vchr_org) < 1000000) {
		tc30_unexpected_leave_cnt++;
		if (tc30_unexpected_leave_cnt < 3)
			tc30->to_check_chr_type = true;
		ret = tc30_leave(pinfo);
		if (ret < 0 || tc30->is_connect)
			goto err;
	}
	ichg = tc30_get_ibat();
	soc = battery_get_soc();
	if (ichg > 0 && soc > pinfo->data.ta_stop_battery_soc &&
	    ichg < pinfo->data.tc30_ichg_level_threshold) {
		chr_info("%s: is_ui_soc_90 = %d, to_check_chr_type = %d\n",
			__func__, tc30->is_ui_soc_90, tc30->to_check_chr_type);
		ret = tc30_leave(pinfo);
		if (ret < 0 || tc30->is_connect)
			goto err;
	}
	return ret;
err:
	chr_err("%s: failed, is_connect = %d, ret = %d\n", __func__,
		tc30->is_connect, ret);
	return ret;
}

int mtk_tc30_start_algotithm(struct charger_manager *pinfo)
{
	struct mtk_tc30 *tc30 = &pinfo->tc30;
	int ret, vbus;

	if (!pinfo->enable_hv_charging) {
		chr_info("%s: hv charging is disabled\n", __func__);
		if (tc30->is_connect) {
			tc30_leave(pinfo);
			tc30->to_check_chr_type = true;
		}
		return 0;
	}
	if (!tc30->is_enabled) {
		chr_info("%s: stop, tc30 is disabled\n", __func__);
		return 0;
	}
	mutex_lock(&tc30->access_lock);
	__pm_stay_awake(tc30->suspend_lock);
	if (!tc30->is_connect) {
		chr_info("%s: stop, tc30 is not connected\n", __func__);
		ret = -EIO;
		goto out;
	}
	vbus = tc30_get_vbus();
	ret = tc30_check_leave_status(pinfo);
	if (ret >= 0 && tc30->is_connect &&
	    abs(vbus - tc30->ta_vchr) > 999999) {
		ret = tc30_set_ta_vchr(pinfo, tc30->ta_vchr);
		if (ret < 0)
			tc30_leave(pinfo);
	}
out:
	__pm_relax(tc30->suspend_lock);
	mutex_unlock(&tc30->access_lock);
	return ret;
}

int mtk_tc30_plugout_reset(struct charger_manager *pinfo)
{
	struct mtk_tc30 *tc30 = &pinfo->tc30;
	int ret;

	chr_debug("%s: starts\n", __func__);
	tc30->is_connect = false;
	tc30->fast_charging_status = false;
	tc30->is_ui_soc_90 = false;
	tc30->to_check_chr_type = true;
	tc30->is_cable_out_occur = false;
	tc30_unexpected_leave_cnt = 0;
	ret = tc30_enable_vbus_ovp(pinfo, true);
	if (ret < 0)
		chr_err("%s: failed, ret = %d\n", __func__, ret);
	return ret;
}

int mtk_tc30_check_charger(struct charger_manager *pinfo)
{
	struct mtk_tc30 *tc30 = &pinfo->tc30;
	int ret = 0;

	chr_debug("%s: starts\n", __func__);
	if (pinfo->enable_tc30 != true) {
		chr_info("%s: not support check tc30\n", __func__);
		return -ENOTSUPP;
	}
	if (!tc30->is_enabled) {
		chr_info("%s: tc30 is disabled\n", __func__);
		return 0;
	}
	mutex_lock(&tc30->access_lock);
	__pm_stay_awake(tc30->suspend_lock);
	if (tc30->is_cable_out_occur) {
		chr_info("%s: cable out occurred\n", __func__);
		mtk_tc30_plugout_reset(pinfo);
	}
	if (!tc30->to_check_chr_type ||
	    mt_get_charger_type() != STANDARD_CHARGER ||
	    battery_get_soc() < pinfo->data.ta_start_battery_soc ||
	    battery_get_soc() >= pinfo->data.ta_stop_battery_soc) {
		chr_info("%s: not support check tc30\n", __func__);
		goto out;
	}
	tc30_init_ta(pinfo);
	ret = mtk_tc30_reset_ta_vchr(pinfo);
	if (ret < 0)
		goto out;
	ret = tc30_detect_ta(pinfo);
	if (ret >= 0) {
		tc30->to_check_chr_type = false;
		__pm_relax(tc30->suspend_lock);
		mutex_unlock(&tc30->access_lock);
		chr_info("%s: OK, SOC = (%d, %d, %d), to_check = %d, chr_type = %d, ret = %d\n",
			__func__, battery_get_soc(), pinfo->data.ta_start_battery_soc,
			pinfo->data.ta_stop_battery_soc, tc30->to_check_chr_type,
			mt_get_charger_type(), ret);
		return ret;
	}
out:
	chr_info("%s: stop, SOC = (%d, %d, %d), to_check = %d, chr_type = %d, ret = %d\n",
		__func__, battery_get_soc(), pinfo->data.ta_start_battery_soc,
		pinfo->data.ta_stop_battery_soc, tc30->to_check_chr_type,
		mt_get_charger_type(), ret);
	__pm_relax(tc30->suspend_lock);
	mutex_unlock(&tc30->access_lock);
	return ret;
}

void mtk_tc30_set_is_cable_out_occur(struct charger_manager *pinfo, bool out)
{
	mutex_lock(&pinfo->tc30.pmic_sync_lock);
	pinfo->tc30.is_cable_out_occur = out;
	mutex_unlock(&pinfo->tc30.pmic_sync_lock);
}

void mtk_tc30_set_to_check_chr_type(struct charger_manager *pinfo, bool check)
{
	mutex_lock(&pinfo->tc30.access_lock);
	__pm_stay_awake(pinfo->tc30.suspend_lock);
	pinfo->tc30.to_check_chr_type = check;
	__pm_relax(pinfo->tc30.suspend_lock);
	mutex_unlock(&pinfo->tc30.access_lock);
}

void mtk_tc30_set_is_enable(struct charger_manager *pinfo, bool enable)
{
	mutex_lock(&pinfo->tc30.access_lock);
	__pm_stay_awake(pinfo->tc30.suspend_lock);
	pinfo->tc30.is_enabled = enable;
	__pm_relax(pinfo->tc30.suspend_lock);
	mutex_unlock(&pinfo->tc30.access_lock);
	chr_info("%s: enable = %d\n", __func__, enable);
}

bool mtk_tc30_get_to_check_chr_type(struct charger_manager *pinfo)
{
	return pinfo->tc30.to_check_chr_type;
}

bool mtk_tc30_get_is_connect(struct charger_manager *pinfo)
{
	if (pinfo->tc30.is_cable_out_occur)
		return false;
	return pinfo->tc30.is_connect;
}

bool mtk_tc30_get_fast_status(struct charger_manager *pinfo)
{
	return pinfo->tc30.fast_charging_status;
}

bool mtk_tc30_get_is_enable(struct charger_manager *pinfo)
{
	return pinfo->tc30.is_enabled;
}

int mtk_tc30_init(struct charger_manager *pinfo)
{
	struct mtk_tc30 *tc30 = &pinfo->tc30;

	tc30->suspend_lock = wakeup_source_register(NULL,
		"tc30 suspend wakelock");
	mutex_init(&tc30->access_lock);
	mutex_init(&tc30->pmic_sync_lock);
	tc30->ta_vchr_org = 5000000;
	tc30->ta_vchr = 7500000;
	tc30->to_check_chr_type = true;
	tc30->is_enabled = true;
	tc30->is_ui_soc_90 = false;
	chr_debug("%s: done\n", __func__);
	return 0;
}
