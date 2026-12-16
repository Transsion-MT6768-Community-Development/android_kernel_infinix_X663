/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Stock X663 TC 3.0 charger algorithm interface.
 */
#ifndef __MTK_TC30_INTF_H__
#define __MTK_TC30_INTF_H__

struct mtk_tc30 {
	struct mutex access_lock;
	struct mutex pmic_sync_lock;
	struct wakeup_source *suspend_lock;
	int ta_vchr_org;
	int ta_vchr;
	bool to_check_chr_type;
	bool is_cable_out_occur;
	bool is_connect;
	bool is_enabled;
	bool fast_charging_status;
	bool is_ui_soc_90;
};

#ifdef CONFIG_MTK_TC30_SUPPORT
extern int mtk_tc30_init(struct charger_manager *pinfo);
extern int mtk_tc30_reset_ta_vchr(struct charger_manager *pinfo);
extern int tc30_leave(struct charger_manager *pinfo);
extern int mtk_tc30_plugout_reset(struct charger_manager *pinfo);
extern int mtk_tc30_check_charger(struct charger_manager *pinfo);
extern int mtk_tc30_start_algotithm(struct charger_manager *pinfo);
extern int mtk_tc30_set_charging_current(struct charger_manager *pinfo,
	unsigned int *ichg, unsigned int *aicr);
extern void mtk_tc30_set_to_check_chr_type(struct charger_manager *pinfo,
	bool check);
extern void mtk_tc30_set_is_enable(struct charger_manager *pinfo, bool enable);
extern void mtk_tc30_set_is_cable_out_occur(struct charger_manager *pinfo,
	bool out);
extern bool mtk_tc30_get_to_check_chr_type(struct charger_manager *pinfo);
extern bool mtk_tc30_get_is_connect(struct charger_manager *pinfo);
extern bool mtk_tc30_get_fast_status(struct charger_manager *pinfo);
extern bool mtk_tc30_get_is_enable(struct charger_manager *pinfo);
#else
static inline int mtk_tc30_init(struct charger_manager *pinfo)
{
	return -ENOTSUPP;
}
static inline int mtk_tc30_reset_ta_vchr(struct charger_manager *pinfo)
{
	return -ENOTSUPP;
}
static inline int tc30_leave(struct charger_manager *pinfo)
{
	return -ENOTSUPP;
}
static inline int mtk_tc30_plugout_reset(struct charger_manager *pinfo)
{
	return -ENOTSUPP;
}
static inline int mtk_tc30_check_charger(struct charger_manager *pinfo)
{
	return -ENOTSUPP;
}
static inline int mtk_tc30_start_algotithm(struct charger_manager *pinfo)
{
	return -ENOTSUPP;
}
static inline int mtk_tc30_set_charging_current(struct charger_manager *pinfo,
	unsigned int *ichg, unsigned int *aicr)
{
	return -ENOTSUPP;
}
static inline void mtk_tc30_set_to_check_chr_type(
	struct charger_manager *pinfo, bool check)
{
}
static inline void mtk_tc30_set_is_enable(struct charger_manager *pinfo,
	bool enable)
{
}
static inline void mtk_tc30_set_is_cable_out_occur(
	struct charger_manager *pinfo, bool out)
{
}
static inline bool mtk_tc30_get_to_check_chr_type(struct charger_manager *pinfo)
{
	return false;
}
static inline bool mtk_tc30_get_is_connect(struct charger_manager *pinfo)
{
	return false;
}
static inline bool mtk_tc30_get_fast_status(struct charger_manager *pinfo)
{
	return false;
}
static inline bool mtk_tc30_get_is_enable(struct charger_manager *pinfo)
{
	return false;
}
#endif
#endif
