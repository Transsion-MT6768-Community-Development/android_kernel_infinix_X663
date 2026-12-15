// SPDX-License-Identifier: GPL-2.0
/* Reconstructed from fresh X663 stock LCM objects; runtime test pending. */
#include <linux/kernel.h>
#include <linux/string.h>
#include <linux/sched/clock.h>
#include <linux/jiffies.h>
#include "lcm_drv.h"
#include "disp_dts_gpio.h"
/* Stock primary_display.h value; avoid a display-wide include dependency. */
enum { DOZE_SUSPEND = 3 };
extern int primary_display_get_power_mode_nolock(void);

#define MDELAY(n) (lcm_util.mdelay(n))
#define UDELAY(n) (lcm_util.udelay(n))
#define REGFLAG_DELAY 0xfffc
#define REGFLAG_UDELAY 0xfffb
#define REGFLAG_END_OF_TABLE 0xfffd
#define FRAME_WIDTH 1080
#define FRAME_HEIGHT 2400

struct LCM_setting_table {
	unsigned int cmd;
	unsigned char count;
	unsigned char para_list[123];
};

static struct LCM_UTIL_FUNCS lcm_util;
static unsigned int backlight_level;
static unsigned char hbm_state;
static unsigned char hbm_wait;
static unsigned char hbm_transition;
static unsigned char dim_state;
static unsigned long long last_hbm_time;
static unsigned int aod_count;
static unsigned long aod_time __maybe_unused;
#define INIT_COUNT 24
#define RESUME_INIT 21
#define SUSPEND_COUNT 8
#define CUSTOM_ESD 0
#define ESD_ENABLE 0
#define ESD_CMD 0x09
#define ESD_COUNT 3
#define ESD_PARAM0 0x80
#define ESD_PARAM1 0x03
#define ESD_PARAM2 0x06
#define SECOND_ESD_CMD -1
#define LANE_SWAP 0
#define AOD_COUNT 8
#define AOD_ENTER_COUNT 4
#define AOD_SUSPEND_EXIT 0
#define AOD_DIM_EXIT 0
#define AOD_RECORD_TIME 1
#define SUSPEND_RESET_HBM 1

static struct LCM_setting_table init_settings[] = {
	{0x00ff, 3, {0x78, 0x35, 0x06}},
	{0x0045, 1, {0x4c}},
	{0x00c7, 1, {0x00}},
	{0x00ff, 3, {0x78, 0x35, 0x02}},
	{0x0046, 1, {0x19}},
	{0x0047, 1, {0x1f}},
	{0x0048, 1, {0x2b}},
	{0x0051, 1, {0x20}},
	{0x00b4, 1, {0x00}},
	{0x0002, 1, {0xf8}},
	{0x00ff, 3, {0x78, 0x35, 0x09}},
	{0x0091, 1, {0x51}},
	{0x00ff, 3, {0x78, 0x35, 0x00}},
	{0x0053, 1, {0x2c}},
	{0x0035, 1, {0x00}},
	{0x0051, 2, {0x00, 0x00}},
	{0x0011, 0, {}},
	{0xfffc, 120, {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}},
	{0x00ff, 3, {0x78, 0x35, 0x00}},
	{0x0029, 0, {}},
	{0xfffc, 20, {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}},
	{0x00ff, 3, {0x78, 0x35, 0x00}},
	{0x0051, 2, {0x03, 0xff}},
	{0xfffd, 0, {}},
};

static struct LCM_setting_table suspend_settings[] = {
	{0x00ff, 3, {0x78, 0x35, 0x00}},
	{0x0028, 0, {}},
	{0xfffc, 20, {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}},
	{0x0010, 0, {}},
	{0xfffc, 120, {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}},
	{0x00ff, 3, {0x78, 0x35, 0x06}},
	{0x00c5, 1, {0x55}},
	{0xfffc, 150, {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}},
};

static struct LCM_setting_table backlight_settings[] = {
	{0x00ff, 3, {0x78, 0x35, 0x00}},
	{0x0051, 2, {0x03, 0xff}},
	{0xfffd, 0, {}},
};

static struct LCM_setting_table dim_settings[] = {
	{0x0053, 1, {0x2c}},
	{0xfffd, 0, {}},
};

static struct LCM_setting_table hbm_settings[] = {
	{0x00fe, 1, {0x00}},
	{0x0053, 1, {0x20}},
	{0x0038, 0, {}},
	{0x00fe, 1, {0x40}},
	{0x0015, 1, {0x42}},
	{0x00fe, 1, {0x22}},
	{0x005f, 1, {0x01}},
	{0x00fe, 1, {0x00}},
	{0x0051, 2, {0x0f, 0xff}},
	{0xfffd, 0, {}},
	{0x00fe, 1, {0x00}},
	{0x0051, 2, {0x0f, 0xff}},
	{0xfffd, 0, {}},
	{0x00fe, 1, {0x00}},
	{0x0051, 2, {0x07, 0xff}},
	{0x0039, 0, {}},
	{0xfffd, 0, {}},
	{0x00fe, 1, {0x00}},
	{0x0053, 1, {0x20}},
	{0x0051, 2, {0x07, 0xff}},
	{0xfffc, 20, {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}},
	{0xfffd, 0, {}},
};

static struct LCM_setting_table aod_settings[] = {
	{0x00ff, 3, {0x78, 0x35, 0x02}},
	{0x0047, 1, {0x3f}},
	{0x00ff, 3, {0x78, 0x35, 0x00}},
	{0x0053, 1, {0x2e}},
	{0x00ff, 3, {0x78, 0x35, 0x02}},
	{0x0047, 1, {0x1f}},
	{0x00ff, 3, {0x78, 0x35, 0x00}},
	{0x0053, 1, {0x2c}},
};

static void push_table_range(void *cmdq, struct LCM_setting_table *table,
	unsigned int start, unsigned int end)
{
	unsigned int i;

	for (i = start; i < end; i++) {
		switch (table[i].cmd) {
		case REGFLAG_DELAY:
			MDELAY(table[i].count);
			break;
		case REGFLAG_UDELAY:
			UDELAY(table[i].count);
			break;
		case REGFLAG_END_OF_TABLE:
			break;
		default:
			lcm_util.dsi_set_cmdq_V22(cmdq, table[i].cmd,
				table[i].count, table[i].para_list, 1);
			break;
		}
	}
}

static void lcm_set_util_funcs(const struct LCM_UTIL_FUNCS *util)
{
	memcpy(&lcm_util, util, sizeof(lcm_util));
}

static void lcm_get_params(struct LCM_PARAMS *params)
{
	memset(params, 0, sizeof(*params));
	params->type = LCM_TYPE_DSI;
	params->lcm_if = LCM_INTERFACE_DSI0;
	params->lcm_cmd_if = LCM_INTERFACE_DSI0;
	params->width = FRAME_WIDTH;
	params->height = FRAME_HEIGHT;
	params->physical_width = 69;
	params->physical_height = 154;
	params->physical_width_um = 69556;
	params->physical_height_um = 154056;
	params->dsi.mode = CMD_MODE;
	params->dsi.switch_mode = SYNC_PULSE_VDO_MODE;
	params->dsi.LANE_NUM = LCM_FOUR_LANE;
	params->dsi.data_format.trans_seq = LCM_DSI_TRANS_SEQ_MSB_FIRST;
	params->dsi.data_format.format = LCM_DSI_FORMAT_RGB888;
	params->dsi.PS = LCM_PACKED_PS_24BIT_RGB888;
	params->dsi.packet_size = 256;
	params->dsi.vertical_active_line = FRAME_HEIGHT;
	params->dsi.horizontal_active_pixel = FRAME_WIDTH;
	params->dsi.ssc_disable = 1;
	params->dsi.customization_esd_check_enable = CUSTOM_ESD;
	params->dsi.esd_check_enable = ESD_ENABLE;
	params->dsi.clk_lp_per_line_enable = 0;
	params->dsi.lcm_esd_check_table[0].cmd = ESD_CMD;
	params->dsi.lcm_esd_check_table[0].count = ESD_COUNT;
	params->dsi.lcm_esd_check_table[0].para_list[0] = ESD_PARAM0;
	params->dsi.lcm_esd_check_table[0].para_list[1] = ESD_PARAM1;
	params->dsi.lcm_esd_check_table[0].para_list[2] = ESD_PARAM2;
#if SECOND_ESD_CMD >= 0
	params->dsi.lcm_esd_check_table[1].cmd = SECOND_ESD_CMD;
#endif
#if LANE_SWAP
	params->dsi.lane_swap[1][0] = MIPITX_PHY_LANE_0;
#endif
}

static void lcm_init_power(void)
{
	disp_dts_gpio_select_state(DTS_GPIO_STATE_6382_RST_OUT1);
}

static void lcm_suspend_power(void)
{
	disp_dts_gpio_select_state(DTS_GPIO_STATE_6382_RST_OUT0);
}

static void lcm_resume_power(void)
{
	disp_dts_gpio_select_state(DTS_GPIO_STATE_6382_RST_OUT1);
	MDELAY(10);
}

static void lcm_shutdown_power(void)
{
	disp_dts_gpio_select_state(DTS_GPIO_STATE_LCM_RST_OUT0);
	MDELAY(5);
	disp_dts_gpio_select_state(DTS_GPIO_STATE_6382_RST_OUT0);
}

static void lcm_init(void)
{
	disp_dts_gpio_select_state(DTS_GPIO_STATE_LCM_RST_OUT1);
	MDELAY(10);
	disp_dts_gpio_select_state(DTS_GPIO_STATE_LCM_RST_OUT0);
	MDELAY(4);
	disp_dts_gpio_select_state(DTS_GPIO_STATE_LCM_RST_OUT1);
	MDELAY(15);
	push_table_range(NULL, init_settings, 0, RESUME_INIT);
	MDELAY(5);
	push_table_range(NULL, init_settings, RESUME_INIT, INIT_COUNT);
	hbm_state = 0;
}

static void lcm_suspend(void)
{
	push_table_range(NULL, suspend_settings, 0, SUSPEND_COUNT);
#if SUSPEND_RESET_HBM
	hbm_state = 0;
#endif
}

static void lcm_resume(void)
{
	disp_dts_gpio_select_state(DTS_GPIO_STATE_LCM_RST_OUT0);
	MDELAY(4);
	disp_dts_gpio_select_state(DTS_GPIO_STATE_LCM_RST_OUT1);
	MDELAY(10);
	disp_dts_gpio_select_state(DTS_GPIO_STATE_LCM_RST_OUT0);
	MDELAY(4);
	disp_dts_gpio_select_state(DTS_GPIO_STATE_LCM_RST_OUT1);
	MDELAY(15);
	push_table_range(NULL, init_settings, 0, RESUME_INIT);
}

static void lcm_update(unsigned int x, unsigned int y, unsigned int width,
	unsigned int height)
{
	unsigned int x0 = x, y0 = y;
	unsigned int x1 = x0 + width - 1, y1 = y0 + height - 1;
	unsigned int data_array[16];

	data_array[0] = 0x00053902;
	data_array[1] = ((x1 >> 8) << 24) | ((x0 & 0xff) << 16) |
		(x0 & 0xff00) | 0x2a;
	data_array[2] = x1 & 0xff;
	lcm_util.dsi_set_cmdq(data_array, 3, 1);
	data_array[0] = 0x00053902;
	data_array[1] = ((y1 >> 8) << 24) | ((y0 & 0xff) << 16) |
		(y0 & 0xff00) | 0x2b;
	data_array[2] = y1 & 0xff;
	lcm_util.dsi_set_cmdq(data_array, 3, 1);
	data_array[0] = 0x002c3909;
	lcm_util.dsi_set_cmdq(data_array, 1, 0);
}

static unsigned int lcm_compare_id(void)
{
	return 1;
}

static void lcm_setbacklight_cmdq(void *handle, unsigned int level)
{
	unsigned int mapped = level < 256 ? level << 3 : 0x7f8;

	backlight_settings[1].para_list[0] = mapped >> 8;
	backlight_settings[1].para_list[1] = mapped & 0xff;
	backlight_level = mapped;
	if (hbm_transition)
		return;
	if (!dim_state || primary_display_get_power_mode_nolock() == DOZE_SUSPEND) {
		push_table_range(handle, backlight_settings, 0, 3);
		return;
	}
	if (((sched_clock() - last_hbm_time) / 1000 >> 4) > 0x752) {
		push_table_range(handle, dim_settings, 0, 2);
		push_table_range(handle, backlight_settings, 0, 3);
		dim_state = 0;
	} else {
		push_table_range(handle, backlight_settings, 0, 3);
	}
}

static bool lcm_get_hbm_state(void)
{
	return hbm_state;
}

static bool lcm_get_hbm_wait(void)
{
	return hbm_wait;
}

static bool lcm_set_hbm_wait(bool wait)
{
	bool old = hbm_wait;

	hbm_wait = wait;
	return old;
}

static bool lcm_set_hbm_cmdq(bool en, void *qhandle)
{
	bool old = hbm_state;

	en = !!en;
	if (old == en)
		return old;
	if (!en) {
		if (primary_display_get_power_mode_nolock() == DOZE_SUSPEND) {
			push_table_range(qhandle, hbm_settings, 13, 17);
		} else {
			hbm_settings[19].para_list[0] = backlight_level >> 8;
			hbm_settings[19].para_list[1] = backlight_level & 0xff;
			push_table_range(qhandle, hbm_settings, 17, 22);
		}
		last_hbm_time = sched_clock();
		dim_state = 1;
	} else {
		if (primary_display_get_power_mode_nolock() == DOZE_SUSPEND)
			push_table_range(qhandle, hbm_settings, 0, 10);
		else
			push_table_range(qhandle, hbm_settings, 10, 13);
	}
	hbm_transition = en;
	hbm_wait = 1;
	hbm_state = en;
	return old;
}

static void aod_switch_cmdq(void *qhandle, int enter)
{
	if (enter) {
		push_table_range(qhandle, aod_settings, 0, AOD_ENTER_COUNT);
#if AOD_RECORD_TIME
		aod_time = jiffies_to_msecs(jiffies);
#endif
		aod_count++;
	} else {
#if AOD_SUSPEND_EXIT
		push_table_range(qhandle, suspend_settings, 0, SUSPEND_COUNT);
#else
		push_table_range(qhandle, aod_settings, AOD_ENTER_COUNT, AOD_COUNT);
#endif
		aod_count = 0;
#if AOD_DIM_EXIT
		dim_state = 2;
#endif
	}
}

static void aod_switch(int enter)
{
	aod_switch_cmdq(NULL, enter);
}

static unsigned int lcm_ata_check(unsigned char *buffer)
{
	return 1;
}

struct LCM_DRIVER ili7835a_fhdp_dsi_cmd_edo_edo_x663_lcm_drv = {
	.name = "ili7835a_fhdp_dsi_cmd_edo_edo_x663",
	.set_util_funcs = lcm_set_util_funcs,
	.get_params = lcm_get_params,
	.init = lcm_init,
	.suspend = lcm_suspend,
	.resume = lcm_resume,
	.init_power = lcm_init_power,
	.suspend_power = lcm_suspend_power,
	.resume_power = lcm_resume_power,
	.update = lcm_update,
	.compare_id = lcm_compare_id,
	.set_backlight_cmdq = lcm_setbacklight_cmdq,
	.get_hbm_state = lcm_get_hbm_state,
	.get_hbm_wait = lcm_get_hbm_wait,
	.set_hbm_wait = lcm_set_hbm_wait,
	.set_hbm_cmdq = lcm_set_hbm_cmdq,
	.ata_check = lcm_ata_check,
	.aod = aod_switch,
	.aod_switch_cmdq = aod_switch_cmdq,
	.shutdown_power = lcm_shutdown_power,
};
