// SPDX-License-Identifier: GPL-2.0
/* Stock X663 Transsion JEITA and PCB-current handling. */

#include <linux/of.h>
#include "mtk_charger_intf.h"
#include "mtk_charger_init.h"
#include "tran_battery.h"
#include <mt-plat/mtk_boot_common.h>
#include <mt-plat/mtk_thermal_monitor.h>

static int jeita_below_t0_chg_cur;
static int jeita_t0_to_t1_chg_cur = 1000000;
int jeita_t2_to_t3_chg_cur = 2000000;
static int jeita_t3_to_t4_chg_cur = 2000000;
static int jeita_above_t4_chg_cur;
static int jeita_below_t0_input_cur;
static int jeita_t0_to_t1_input_cur = 1000000;
static int jeita_t2_to_t3_input_cur = 2000000;
static int jeita_t3_to_t4_input_cur = 2000000;
static int jeita_above_t4_input_cur;

static bool enable_pcb_tml;
static int pcb_temp_step_one = 43000;
static int pcb_cur_step_one = 200;
static int pcb_temp_step_two = 43000;
static int pcb_cur_step_two = 200;
static int pcb_min_chg_cur = 1000000;
static bool lcd_on;
static int lcd_temp_step_one;
static int lcd_temp_step_two;
static int lcd_cur_step_one;
static int lcd_cur_step_two;
static int lcd_min_chg_cur;
static int current_base;
static int current_delta;
static bool pe_jeita_active;
static bool hvdcp20_jeita_active;
static bool tc30_jeita_active;
int tran_force_current_ma;
unsigned int tran_bat_temp;
bool pcb_thermal_store_ok;
int pcb_debug_temp_step_one;
int pcb_debug_cur_step_one;
int pcb_debug_temp_step_two;
int pcb_debug_cur_step_two;
int pcb_debug_min_chg_cur;

static u32 tran_read_u32(struct device_node *np, const char *name,
	u32 default_value)
{
	u32 value;

	if (np && of_property_read_u32(np, name, &value) == 0)
		return value;
	return default_value;
}

int mtk_tran_jeita_parse_dt(void)
{
	struct device_node *np;

	np = of_find_compatible_node(NULL, NULL, "tran,chg_fun");
	jeita_below_t0_chg_cur = tran_read_u32(np, "jeita_below_t0_chg_cur", 0);
	jeita_t0_to_t1_chg_cur = tran_read_u32(np, "jeita_t0_to_t1_chg_cur", 1000000);
	jeita_t2_to_t3_chg_cur = tran_read_u32(np, "jeita_t2_to_t3_chg_cur", 2000000);
	jeita_t3_to_t4_chg_cur = tran_read_u32(np, "jeita_t3_to_t4_chg_cur", 2000000);
	jeita_above_t4_chg_cur = tran_read_u32(np, "jeita_above_t4_chg_cur", 0);
	jeita_below_t0_input_cur = tran_read_u32(np, "jeita_below_t0_input_cur", 0);
	jeita_t0_to_t1_input_cur = tran_read_u32(np, "jeita_t0_to_t1_input_cur", 1000000);
	jeita_t2_to_t3_input_cur = tran_read_u32(np, "jeita_t2_to_t3_input_cur", 2000000);
	jeita_t3_to_t4_input_cur = tran_read_u32(np, "jeita_t3_to_t4_input_cur", 2000000);
	jeita_above_t4_input_cur = tran_read_u32(np, "jeita_above_t4_input_cur", 0);
	enable_pcb_tml = of_property_read_bool(np, "enable_pcb_tml");
	pcb_temp_step_one = tran_read_u32(np, "pcb_temp_step_one", 43000);
	pcb_cur_step_one = tran_read_u32(np, "pcb_cur_step_one", 200);
	pcb_temp_step_two = tran_read_u32(np, "pcb_temp_step_two", 43000);
	pcb_cur_step_two = tran_read_u32(np, "pcb_cur_step_two", 200);
	pcb_min_chg_cur = tran_read_u32(np, "pcb_min_chg_cur", 1000000);
	lcd_on = of_property_read_bool(np, "en_lcd_on_tml");
	if (np)
		of_node_put(np);
	return 0;
}

void change_current_by_pcb_temp(void)
{
	int temp, reduction = 0;
	int step_one, cur_one, step_two, cur_two;

	temp = mtk_thermal_get_temp(9);
	if (temp == -1250040)
		return;
	if (pcb_thermal_store_ok) {
		step_one = pcb_debug_temp_step_one;
		cur_one = pcb_debug_cur_step_one;
		step_two = pcb_debug_temp_step_two;
		cur_two = pcb_debug_cur_step_two;
	} else if (!lcd_on) {
		step_one = pcb_temp_step_one;
		cur_one = pcb_cur_step_one;
		step_two = pcb_temp_step_two;
		cur_two = pcb_cur_step_two;
	} else {
		step_one = lcd_temp_step_one;
		cur_one = lcd_cur_step_one;
		step_two = lcd_temp_step_two;
		cur_two = lcd_cur_step_two;
	}

	if (temp >= step_one && temp <= step_two)
		reduction = cur_one * (temp - step_one);
	else if (temp >= step_two)
		reduction = cur_one * (step_two - step_one) +
			cur_two * (temp - step_two);
	if (reduction < 0)
		reduction = 0;
	if (reduction <= current_delta)
		reduction = current_delta;
	current_delta = reduction;
}

void change_current_by_temp(struct charger_manager *info)
{
	struct charger_data *pdata = &info->chg1_data;
	int current_value;
	int minimum_current;

	if (!enable_pcb_tml)
		return;
	change_current_by_pcb_temp();
	minimum_current = pcb_thermal_store_ok ? pcb_debug_min_chg_cur :
		(lcd_on ? lcd_min_chg_cur : pcb_min_chg_cur);
	if (current_delta < current_base) {
		if (current_delta < 0)
			current_delta = 0;
	} else {
		current_delta = current_base - minimum_current;
	}
	current_value = current_base - current_delta;
	if (pcb_thermal_store_ok) {
		if (current_value < pcb_debug_min_chg_cur)
			current_value = pcb_debug_min_chg_cur;
	} else if (!lcd_on && current_value < pcb_min_chg_cur &&
		   info->sw_jeita.sm >= TEMP_T2_TO_T3) {
		current_value = pcb_min_chg_cur;
	} else if (lcd_on && current_value < lcd_min_chg_cur) {
		current_value = lcd_min_chg_cur;
	}
	if (!pe_jeita_active && !hvdcp20_jeita_active && !tc30_jeita_active &&
	    !mtk_pdc_check_charger(info) && info->chr_type != WIRELESS_CHARGER)
		pdata->input_current_limit = current_value;
	pdata->charging_current_limit = current_value;
}


void change_current_by_call_stats(struct charger_manager *info)
{
	if (tran_bat_temp == 2 && info->chg1_data.charging_current_limit > 1200000)
		info->chg1_data.charging_current_limit = 1200000;
}

int set_jeita_charging_current(struct charger_manager *info,
	struct charger_data *pdata)
{
	if (!info || !pdata)
		return 0;
	pe_jeita_active = false;
	hvdcp20_jeita_active = false;
	tc30_jeita_active = false;
	if (info->chr_type != STANDARD_CHARGER &&
	    info->chr_type != WIRELESS_CHARGER)
		return 0;
	if (!info->enable_sw_jeita)
		return 0;
	current_base = info->data.ac_charger_current;
	if (mtk_is_pep_series_connect(info) || mtk_pe_get_is_connect(info)) {
		current_base = info->data.ta_ac_charger_current;
		pe_jeita_active = true;
	}
	if (mtk_hvdcp20_get_is_connect(info)) {
		current_base = info->data.ta_ac_charger_current;
		hvdcp20_jeita_active = true;
	}
	if (mtk_tc30_get_is_connect(info)) {
		current_base = info->data.ta_ac_charger_current;
		tc30_jeita_active = true;
	}
	if (mtk_pdc_check_charger(info))
		current_base = info->data.ta_ac_charger_current;
	if (info->chr_type == WIRELESS_CHARGER)
		current_base = pdata->charging_current_limit;

	switch (info->sw_jeita.sm) {
	case TEMP_BELOW_T0:
		pdata->input_current_limit = jeita_below_t0_input_cur;
		pdata->charging_current_limit = jeita_below_t0_chg_cur;
		break;
	case TEMP_T0_TO_T1:
	case TEMP_T1_TO_T2:
		pdata->input_current_limit = jeita_t0_to_t1_input_cur;
		pdata->charging_current_limit = jeita_t0_to_t1_chg_cur;
		break;
	case TEMP_T2_TO_T3:
		if (pe_jeita_active || hvdcp20_jeita_active) {
			pdata->input_current_limit = info->data.ta_ac_9v_input_current;
			pdata->charging_current_limit = info->data.ta_ac_charger_current;
		} else if (tc30_jeita_active) {
			pdata->input_current_limit = info->data.ta_ac_7v_input_current;
			pdata->charging_current_limit = info->data.ta_ac_charger_current;
		} else if (!mtk_pdc_check_charger(info) &&
			   info->chr_type != WIRELESS_CHARGER) {
			pdata->input_current_limit = jeita_t2_to_t3_input_cur;
			pdata->charging_current_limit = jeita_t2_to_t3_chg_cur;
		}
		break;
	case TEMP_T3_TO_T4:
		pdata->input_current_limit = jeita_t3_to_t4_input_cur;
		pdata->charging_current_limit = jeita_t3_to_t4_chg_cur;
		break;
	case TEMP_ABOVE_T4:
		pdata->input_current_limit = jeita_above_t4_input_cur;
		pdata->charging_current_limit = jeita_above_t4_chg_cur;
		break;
	default:
		break;
	}
	current_delta = current_base - pdata->charging_current_limit;
	if (get_boot_mode() != META_BOOT && get_boot_mode() != ADVMETA_BOOT &&
	    info->sw_jeita.sm != TEMP_BELOW_T0 &&
	    info->sw_jeita.sm != TEMP_ABOVE_T4) {
		change_current_by_temp(info);
		change_current_by_call_stats(info);
	}
	if (tran_force_current_ma) {
		pdata->input_current_limit = tran_force_current_ma * 1000;
		pdata->charging_current_limit = tran_force_current_ma * 1000;
	}
	return 0;
}
