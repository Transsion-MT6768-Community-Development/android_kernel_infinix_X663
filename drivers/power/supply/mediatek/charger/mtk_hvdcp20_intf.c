// SPDX-License-Identifier: GPL-2.0
/*
 * Stock X663 HVDCP 2.0 charger algorithm.
 */

#include <linux/delay.h>
#include <linux/errno.h>
#include <linux/mutex.h>
#include <mt-plat/upmu_common.h>
#include <mt6358/mtk_pmic_api.h>
#include "mtk_charger_intf.h"
#include "mtk_charger_init.h"

_Static_assert(sizeof(struct mtk_hvdcp20) == 0x58,
	"stock hvdcp20 state layout");

static int hvdcp20_unexpected_leave_cnt;
static bool hvdcp20_vusb_recovery;

/* Unit of the following functions is uV or uA. */
int hvdcp20_get_vbus(void)
{
	return battery_get_vbus() * 1000;
}

int hvdcp20_get_vbat(void)
{
	return pmic_get_battery_voltage() * 1000;
}

int hvdcp20_get_ibat(void)
{
	return battery_get_bat_current() * 100;
}

int hvdcp20_enable_vbus_ovp(struct charger_manager *pinfo, bool enable)
{
	int ret;

	ret = pmic_enable_hw_vbus_ovp(enable);
	if (ret < 0)
		chr_err("%s: failed, ret = %d\n", __func__, ret);
	else
		charger_enable_vbus_ovp(pinfo, enable, false);
	return ret;
}

int hvdcp20_leave(struct charger_manager *pinfo)
{
	int ret;

	ret = mtk_hvdcp20_reset_ta_vchr(pinfo);
	if (ret < 0 || pinfo->hvdcp20.is_connect)
		chr_err("%s: failed, is_connect = %d, ret = %d\n", __func__,
			pinfo->hvdcp20.is_connect, ret);
	else
		hvdcp20_enable_vbus_ovp(pinfo, true);
	return ret;
}

int mtk_hvdcp20_reset_ta_vchr(struct charger_manager *pinfo)
{
	struct mtk_hvdcp20 *hvdcp20 = &pinfo->hvdcp20;
	bool chg2_chip_enabled = false;
	int retry_cnt;
	int ret;

	ret = charger_dev_set_dp_dm_recover(pinfo->chg1_dev);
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
		if (abs(hvdcp20_get_vbus() - hvdcp20->ta_vchr_org) <= 1000000) {
			hvdcp20->is_connect = false;
			break;
		}
	}
	return ret;
}

int __hvdcp20_set_ta_vchr(struct charger_manager *pinfo)
{
	bool chg2_chip_enabled = false;
	int ret;

	if (pinfo->hvdcp20.is_cable_out_occur) {
		chr_err("%s: failed, cable out\n", __func__);
		return -EIO;
	}
	if (pinfo->chg2_dev) {
		charger_dev_is_chip_enabled(pinfo->chg2_dev, &chg2_chip_enabled);
		if (chg2_chip_enabled)
			charger_dev_enable(pinfo->chg2_dev, false);
	}
	ret = charger_dev_set_dp_0_6_v(pinfo->chg1_dev);
	if (ret < 0)
		goto err;
	ret = charger_dev_set_dp_3_0_v(pinfo->chg1_dev, true);
	if (ret < 0)
		goto err;
	ret = charger_dev_set_dm_0_6_v(pinfo->chg1_dev);
	if (ret < 0)
		goto err;
	msleep(250);
	return 0;
err:
	chr_err("%s: failed, ret = %d\n", __func__, ret);
	return ret;
}

int hvdcp20_set_ta_vchr(struct charger_manager *pinfo, u32 chr_volt)
{
	int ret, vchr_before, vchr_after, vchr_delta, chr_type;
	int retry_cnt = 0;

	while (true) {
		vchr_before = hvdcp20_get_vbus();
		ret = __hvdcp20_set_ta_vchr(pinfo);
		vchr_after = hvdcp20_get_vbus();
		vchr_delta = abs(vchr_after - chr_volt);
		chr_info("%s: try_cnt = %d, v_before = %d, ret = %d, v_after = %d, v_delta = %d\n",
			__func__, retry_cnt, vchr_before, ret, vchr_after,
			vchr_delta);
		if (ret == 0 && vchr_delta < 1000000)
			return 0;
		if (pinfo->hvdcp20.is_cable_out_occur)
			return -EIO;
		chr_type = mt_get_charger_type();
		if (retry_cnt != 0)
			break;
		if (chr_type == CHARGER_UNKNOWN)
			return -EIO;
		retry_cnt = 1;
		if (!pinfo->enable_hv_charging)
			return -EIO;
	}
	return -EIO;
}

int hvdcp20_detect_ta(struct charger_manager *pinfo)
{
	struct mtk_hvdcp20 *hvdcp20 = &pinfo->hvdcp20;
	int ret;

	ret = hvdcp20_enable_vbus_ovp(pinfo, false);
	if (ret >= 0) {
		ret = hvdcp20_set_ta_vchr(pinfo, hvdcp20->ta_vchr);
		if (ret >= 0) {
			pinfo->enable_pe_4 = false;
			pinfo->enable_pe_2 = false;
			pinfo->tc30.is_cable_out_occur = false;
			hvdcp20->is_connect = true;
			hvdcp20->fast_charging_status = true;
			mtk_chgstat_pump(pinfo);
			return ret;
		}
		hvdcp20->to_check_chr_type = false;
	}
	hvdcp20->is_connect = false;
	mtk_hvdcp20_reset_ta_vchr(pinfo);
	hvdcp20_enable_vbus_ovp(pinfo, true);
	return ret;
}

int hvdcp20_init_ta(struct charger_manager *pinfo)
{
	pinfo->hvdcp20.is_cable_out_occur = false;
	pinfo->hvdcp20.is_connect = false;
	pinfo->hvdcp20.fast_charging_status = false;
	return 0;
}

int mtk_hvdcp20_set_charging_current(struct charger_manager *pinfo,
	unsigned int *ichg, unsigned int *aicr)
{
	if (!pinfo->hvdcp20.is_connect)
		return -1;
	*aicr = 2000000;
	*ichg = pinfo->data.ta_ac_charger_current;
	return 0;
}

static inline int hvdcp20_check_leave_status(struct charger_manager *pinfo)
{
	struct mtk_hvdcp20 *hvdcp20 = &pinfo->hvdcp20;
	int ichg, soc, vbus;
	int ret = 0;
	bool leaving = false;

	vbus = hvdcp20_get_vbus();
	if (abs(vbus - hvdcp20->ta_vchr_org) < 1000000) {
		hvdcp20_unexpected_leave_cnt++;
		if (hvdcp20_unexpected_leave_cnt < 3)
			hvdcp20->to_check_chr_type = true;
		ret = hvdcp20_leave(pinfo);
		leaving = true;
		goto out;
	}
	ichg = hvdcp20_get_ibat();
	soc = battery_get_soc();
	if (ichg > 0 && soc > pinfo->data.ta_stop_battery_soc &&
	    ichg < pinfo->data.hvdcp20_ichg_level_threshold) {
		ret = hvdcp20_leave(pinfo);
		leaving = true;
	}
out:
	if (leaving && (ret < 0 || hvdcp20->is_connect))
		chr_err("%s: failed, is_connect = %d, ret = %d\n", __func__,
			hvdcp20->is_connect, ret);
	return ret;
}

int mtk_hvdcp20_start_algotithm(struct charger_manager *pinfo)
{
	struct mtk_hvdcp20 *hvdcp20 = &pinfo->hvdcp20;
	int ret, vbus;

	if (!pinfo->enable_hv_charging) {
		chr_info("%s: hv charging is disabled\n", __func__);
		if (hvdcp20->is_connect) {
			hvdcp20_leave(pinfo);
			hvdcp20->to_check_chr_type = true;
		}
		return 0;
	}
	if (!hvdcp20->is_enabled) {
		chr_info("%s: stop, hvdcp20 is disabled\n", __func__);
		return 0;
	}
	mutex_lock(&hvdcp20->access_lock);
	__pm_stay_awake(hvdcp20->suspend_lock);
	if (!hvdcp20->is_connect) {
		chr_info("%s: stop, hvdcp20 is not connected\n", __func__);
		ret = -EIO;
		goto out;
	}
	vbus = hvdcp20_get_vbus();
	ret = hvdcp20_check_leave_status(pinfo);
	if (ret >= 0 && hvdcp20->is_connect) {
		if (abs(vbus - hvdcp20->ta_vchr) > 999999) {
			ret = hvdcp20_set_ta_vchr(pinfo, hvdcp20->ta_vchr);
			if (ret < 0)
				hvdcp20_leave(pinfo);
		}
		mt6358_upmu_set_rg_vusb_vocal(hvdcp20_vusb_recovery ? 4 : 3);
		mt6358_upmu_set_rg_vusb_vosel(hvdcp20_vusb_recovery ? 10 : 0);
		hvdcp20_vusb_recovery = !hvdcp20_vusb_recovery;
	}
out:
	__pm_relax(hvdcp20->suspend_lock);
	mutex_unlock(&hvdcp20->access_lock);
	return ret;
}

int mtk_hvdcp20_plugout_reset(struct charger_manager *pinfo)
{
	struct mtk_hvdcp20 *hvdcp20 = &pinfo->hvdcp20;
	int ret;

	hvdcp20->is_connect = false;
	hvdcp20->fast_charging_status = false;
	hvdcp20->to_check_chr_type = true;
	hvdcp20->is_cable_out_occur = false;
	hvdcp20_unexpected_leave_cnt = 0;
	ret = hvdcp20_enable_vbus_ovp(pinfo, true);
	if (ret < 0)
		chr_err("%s: failed, ret = %d\n", __func__, ret);
	return ret;
}

int mtk_hvdcp20_check_charger(struct charger_manager *pinfo)
{
	struct mtk_hvdcp20 *hvdcp20 = &pinfo->hvdcp20;
	int ret = 0;

	if (pinfo->enable_hvdcp20 != true)
		return -ENOTSUPP;
	if (!hvdcp20->to_check_chr_type)
		return 0;
	mutex_lock(&hvdcp20->access_lock);
	__pm_stay_awake(hvdcp20->suspend_lock);
	if (hvdcp20->is_cable_out_occur)
		mtk_hvdcp20_plugout_reset(pinfo);
	if (!hvdcp20->to_check_chr_type ||
	    mt_get_charger_type() != STANDARD_CHARGER ||
	    battery_get_soc() < pinfo->data.ta_start_battery_soc ||
	    battery_get_soc() >= pinfo->data.ta_stop_battery_soc)
		goto out;
	hvdcp20_init_ta(pinfo);
	ret = mtk_hvdcp20_reset_ta_vchr(pinfo);
	if (ret < 0)
		goto out;
	ret = hvdcp20_detect_ta(pinfo);
	if (ret >= 0) {
		hvdcp20->to_check_chr_type = false;
		__pm_relax(hvdcp20->suspend_lock);
		mutex_unlock(&hvdcp20->access_lock);
		chr_info("%s: OK, is_connect = %d\n", __func__,
			hvdcp20->is_connect);
		return ret;
	}
	mtk_hvdcp20_reset_ta_vchr(pinfo);
out:
	chr_info("%s: stop, SOC = (%d, %d, %d), to_check = %d, chr_type = %d, ret = %d\n",
		__func__, battery_get_soc(), pinfo->data.ta_start_battery_soc,
		pinfo->data.ta_stop_battery_soc, hvdcp20->to_check_chr_type,
		mt_get_charger_type(), ret);
	__pm_relax(hvdcp20->suspend_lock);
	mutex_unlock(&hvdcp20->access_lock);
	return ret;
}

void mtk_hvdcp20_set_is_cable_out_occur(struct charger_manager *pinfo,
	bool out)
{
	mutex_lock(&pinfo->hvdcp20.pmic_sync_lock);
	pinfo->hvdcp20.is_cable_out_occur = out;
	mutex_unlock(&pinfo->hvdcp20.pmic_sync_lock);
}

void mtk_hvdcp20_set_to_check_chr_type(struct charger_manager *pinfo,
	bool check)
{
	mutex_lock(&pinfo->hvdcp20.access_lock);
	__pm_stay_awake(pinfo->hvdcp20.suspend_lock);
	pinfo->hvdcp20.to_check_chr_type = check;
	__pm_relax(pinfo->hvdcp20.suspend_lock);
	mutex_unlock(&pinfo->hvdcp20.access_lock);
}

void mtk_hvdcp20_set_is_enable(struct charger_manager *pinfo, bool enable)
{
	mutex_lock(&pinfo->hvdcp20.access_lock);
	__pm_stay_awake(pinfo->hvdcp20.suspend_lock);
	pinfo->hvdcp20.is_enabled = enable;
	__pm_relax(pinfo->hvdcp20.suspend_lock);
	mutex_unlock(&pinfo->hvdcp20.access_lock);
}

bool mtk_hvdcp20_get_to_check_chr_type(struct charger_manager *pinfo)
{
	return pinfo->hvdcp20.to_check_chr_type;
}

bool mtk_hvdcp20_get_is_connect(struct charger_manager *pinfo)
{
	if (pinfo->hvdcp20.is_cable_out_occur)
		return false;
	return pinfo->hvdcp20.is_connect;
}

bool mtk_hvdcp20_get_fast_status(struct charger_manager *pinfo)
{
	return pinfo->hvdcp20.fast_charging_status;
}

bool mtk_hvdcp20_get_is_enable(struct charger_manager *pinfo)
{
	return pinfo->hvdcp20.is_enabled;
}

int mtk_hvdcp20_init(struct charger_manager *pinfo)
{
	struct mtk_hvdcp20 *hvdcp20 = &pinfo->hvdcp20;

	hvdcp20->suspend_lock = wakeup_source_register(NULL,
		"hvdcp20 suspend wakelock");
	mutex_init(&hvdcp20->access_lock);
	mutex_init(&hvdcp20->pmic_sync_lock);
	hvdcp20->ta_vchr_org = 5000000;
	hvdcp20->ta_vchr = 9000000;
	hvdcp20->to_check_chr_type = true;
	hvdcp20->is_enabled = true;
	return 0;
}
