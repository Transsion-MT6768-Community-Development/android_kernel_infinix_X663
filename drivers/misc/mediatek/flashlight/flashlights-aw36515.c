// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2022 MediaTek Inc.
 *
 * X663 AW36515 reconstruction based on stock Ghidra functions and AArch64
 * disassembly. Current tables come from stock address 0xffffff80097568f8.
 * Runtime verification is still required.
 */

#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/init.h>
#include <linux/types.h>
#include <linux/wait.h>
#include <linux/slab.h>
#include <linux/fs.h>
#include <linux/sched.h>
#include <linux/poll.h>
#include <linux/device.h>
#include <linux/interrupt.h>
#include <linux/delay.h>
#include <linux/platform_device.h>
#include <linux/cdev.h>
#include <linux/err.h>
#include <linux/errno.h>
#include <linux/time.h>
#include <linux/io.h>
#include <linux/uaccess.h>
#include <linux/hrtimer.h>
#include <linux/ktime.h>
#include <linux/version.h>
#include <linux/mutex.h>
#include <linux/i2c.h>
#include <linux/leds.h>
#include <linux/pinctrl/consumer.h>
#include "flashlight-core.h"
#include "flashlight-dt.h"
/* define device tree */
/* TODO: modify temp device tree name */
#ifndef AW36515_DTNAME_I2C
#define AW36515_DTNAME_I2C "mediatek,strobe_main"
#endif
/* define device tree */
/* TODO: modify temp device tree name */
#ifndef AW36515_DTNAME
#define AW36515_DTNAME "mediatek,flashlights_aw36515"
#endif

#define AW36515_NAME "flashlights-aw36515"

/* define registers */
#define AW36515_REG_ENABLE			0x01
#define AW36515_REG_IVFM				0x02
#define AW36515_REG_FLASH_LEVEL_LED1	0x03
#define AW36515_REG_FLASH_LEVEL_LED2 0x04
#define AW36515_REG_TORCH_LEVEL_LED1	0x05
#define AW36515_REG_TORCH_LEVEL_LED2	0x06
#define AW36515_REG_BOOST_CONFIG		0x07
#define AW36515_REG_TIMING_CONFIG	0x08
#define AW36515_REG_TEMP				0x09
#define AW36515_REG_FLAG1			0x0A
#define AW36515_REG_FLAG2			0x0B
#define AW36515_REG_DEVICE_ID		0x0C


#define AW36515_PINCTRL_PIN_HWEN 0
#define AW36515_PINCTRL_PINSTATE_LOW 0
#define AW36515_PINCTRL_PINSTATE_HIGH 1
#define AW36515_PINCTRL_STATE_HWEN_HIGH "aw36515hwen_high"
#define AW36515_PINCTRL_STATE_HWEN_LOW  "aw36515hwen_low"
static struct pinctrl *aw36515_pinctrl;
static struct pinctrl_state *aw36515_hwen_high;
static struct pinctrl_state *aw36515_hwen_low;

/* define channel, level */
#define AW36515_CHANNEL_NUM 2
#define AW36515_CHANNEL_CH1 0
#define AW36515_CHANNEL_CH2 1

#define AW36515_NONE (-1)
#define AW36515_DISABLE 0
#define AW36515_ENABLE 1
#define AW36515_ENABLE_TORCH 1
#define AW36515_ENABLE_FLASH 2
#define AW36515_WAIT_TIME 3
#define AW36515_RETRY_TIMES 3

//IC para struct: some static, some auto generate
struct flashlight_dev_para_struct {
	int min_flash_duty;//min duty supported by IC flash mode(auto generate)
	int flashmode;//if this time flashlight operate use flash mode(auto generate)
	int max_torch_current;//max duty supported by IC torch mode(static, config by developer)
	int max_flash_current;//max duty supported by IC flash mode(static, config by developer)
	int duty_num;//save duty num(auto generate)
	int duty_reg_code[30];//save IC reg code by duty(auto generate)
};

//project para struct: static, config by developer
struct project_current_config_struct {
	int hw_limit[2];//hardware limit, [0]torch current limit, [1]flash current limit
	int sysui_torch[2];//sysui torch, [0]low1 level current, [1]low2 level current
	int fac_flash;//factory mode current
	int faceid_torch;//face id current
	int torch_360;//torch_360 current
	int phonecall;//phonecall reminder current
	int torch_duty_range[2];//slide control torch current, [0]min, [1]max
	int duty_num;//app duty num
	int app_duty_current[30];//app duty current
};

/* define mutex, work queue and timer */
static DEFINE_MUTEX(aw36515_mutex);
static struct work_struct aw36515_work_ch1;
static struct work_struct aw36515_work_ch2;
static struct hrtimer aw36515_timer_ch1;
static struct hrtimer aw36515_timer_ch2;
static unsigned int aw36515_timeout_ms[AW36515_CHANNEL_NUM];
static struct flashlight_dev_para_struct aw36515_para[AW36515_CHANNEL_NUM];
static struct project_current_config_struct
g_project_current_config[AW36515_CHANNEL_NUM] = {
	[AW36515_CHANNEL_CH1] = {
		.hw_limit = {1000, 2000},
		.sysui_torch = {124, 165},
		.fac_flash = 600,
		.faceid_torch = 22,
		.torch_360 = 72,
		.phonecall = 22,
		.torch_duty_range = {10, 150},
		.duty_num = 30,
		.app_duty_current = {
			22, 90, 158, 226, 294, 362, 430, 498, 566, 634,
			702, 770, 838, 906, 974, 1042, 1110, 1178, 1246, 1314,
			1382, 1450, 1518, 1586, 1654, 1722, 1790, 1858, 1926, 1994
		},
	},
	[AW36515_CHANNEL_CH2] = {
		.hw_limit = {250, 500},
		.sysui_torch = {182, 182},
		.fac_flash = 235,
		.faceid_torch = 182,
		.torch_360 = 182,
		.phonecall = 182,
		.torch_duty_range = {80, 170},
		.duty_num = 2,
		.app_duty_current = {182, 285},
	},
};
/* define usage count */
static int use_count;
/* define i2c */
static struct i2c_client *AW36515_i2c_client;



/* platform data */
struct aw36515_platform_data {
	u8 torch_pin_enable;
	u8 pam_sync_pin_enable;
	u8 thermal_comp_mode_enable;
	u8 strobe_pin_disable;
	u8 vout_mode_enable;
};

/* aw36515 chip data */
struct aw36515_chip_data {
	struct i2c_client *client;
	struct aw36515_platform_data *pdata;
	struct mutex lock;
	u8 last_flag;
	u8 no_pdata;
};

static int aw36515_flash_read(struct i2c_client *client, u8 reg)
{
	int ret;
	//char data = 0;
	struct aw36515_chip_data *chip = i2c_get_clientdata(client);

	mutex_lock(&chip->lock);
	ret = i2c_smbus_read_byte_data(client, reg);
	mutex_unlock(&chip->lock);
	pr_info("%s reg:0x%x val:0x%x\n", __func__, reg, ret);
	if (ret < 0)
		pr_info("failed reading at 0x%02x\n", reg);

	return ret;
}

/******************************************************************************
 * aw36515 operations
 *****************************************************************************/

/* i2c wrapper function */
static int aw36515_flash_write(struct i2c_client *client, u8 reg, u8 val)
{

	int ret;
	struct aw36515_chip_data *chip = i2c_get_clientdata(client);

	mutex_lock(&chip->lock);
	ret = i2c_smbus_write_byte_data(client, reg, val);
	mutex_unlock(&chip->lock);

	if (ret < 0)
		pr_info("failed writing at 0x%02x\n", reg);

	return ret;

}


/******************************************************************************
 * Pinctrl configuration
 *****************************************************************************/
static int aw36515_pinctrl_init(struct platform_device *pdev)
{
	int ret = 0;

	pr_info("%s in\n", __func__);
	/* get pinctrl */
	aw36515_pinctrl = devm_pinctrl_get(&pdev->dev);
	if (IS_ERR(aw36515_pinctrl)) {
		pr_info("Failed to get flashlight pinctrl.\n");
		ret = PTR_ERR(aw36515_pinctrl);
		return ret;
	}

	/* Flashlight HWEN pin initialization */
	aw36515_hwen_high = pinctrl_lookup_state(aw36515_pinctrl,
		AW36515_PINCTRL_STATE_HWEN_HIGH);
	if (IS_ERR(aw36515_hwen_high)) {
		pr_info("Failed to init (%s)\n",
			AW36515_PINCTRL_STATE_HWEN_HIGH);
		ret = PTR_ERR(aw36515_hwen_high);
	}
	aw36515_hwen_low = pinctrl_lookup_state(aw36515_pinctrl,
		AW36515_PINCTRL_STATE_HWEN_LOW);
	if (IS_ERR(aw36515_hwen_low)) {
		pr_info("Failed to init (%s)\n", AW36515_PINCTRL_STATE_HWEN_LOW);
		ret = PTR_ERR(aw36515_hwen_low);
	}
	pr_info("%s out\n", __func__);
	return ret;
}


static int aw36515_pinctrl_set(int pin, int state)
{
	struct pinctrl_state *pinctrl_state;

	if (pin != AW36515_PINCTRL_PIN_HWEN)
		return -EINVAL;
	if (IS_ERR(aw36515_pinctrl)) {
		pr_info("pinctrl is not available\n");
		return -1;
	}
	if (state == AW36515_PINCTRL_PINSTATE_HIGH)
		pinctrl_state = aw36515_hwen_high;
	else if (state == AW36515_PINCTRL_PINSTATE_LOW)
		pinctrl_state = aw36515_hwen_low;
	else
		return -EINVAL;
	if (IS_ERR(pinctrl_state)) {
		pr_info("set err, pin(%d) state(%d)\n", pin, state);
		return -1;
	}

	return pinctrl_select_state(aw36515_pinctrl, pinctrl_state);
}

static int aw36515_decouple_mode;
static int aw36515_keepstate_decouple_mode;
static int aw36515_en_ch1;
static int aw36515_en_ch2;
static int aw36515_set_torch_brightness(int channel, int regval)
{
	int ret;

	if (channel == AW36515_CHANNEL_CH1)
		ret = aw36515_flash_write(AW36515_i2c_client,
			AW36515_REG_TORCH_LEVEL_LED1, regval);
	else if (channel == AW36515_CHANNEL_CH2)
		ret = aw36515_flash_write(AW36515_i2c_client,
			AW36515_REG_TORCH_LEVEL_LED2, regval);
	else
		return -EINVAL;
	mdelay(AW36515_WAIT_TIME);

	return ret;
}

static int aw36515_set_strobe_brightness(int channel, int regval)
{
	int ret;

	if (channel == AW36515_CHANNEL_CH1)
		ret = aw36515_flash_write(AW36515_i2c_client,
			AW36515_REG_FLASH_LEVEL_LED1, regval);
	else if (channel == AW36515_CHANNEL_CH2)
		ret = aw36515_flash_write(AW36515_i2c_client,
			AW36515_REG_FLASH_LEVEL_LED2, regval);
	else
		return -EINVAL;
	mdelay(AW36515_WAIT_TIME);

	return ret;
}

static int aw36515_is_torch(int channel,int level)
{
	if (level >= aw36515_para[channel].min_flash_duty)
		return -1;

	return 0;
}

static int aw36515_verify_level(int channel, int level)
{
	if (level < 0)
		level = 0;
	else if (level >= aw36515_para[channel].duty_num)
		level = aw36515_para[channel].duty_num - 1;

	return level;
}

/* flashlight enable function */
static int aw36515_enable(int channel)
{
	int enableregval = 0;

	if (channel == AW36515_CHANNEL_CH1) {
		if (aw36515_en_ch1 == AW36515_ENABLE_FLASH) {
			aw36515_flash_write(AW36515_i2c_client,
				AW36515_REG_ENABLE, 0x0D);
		} else{
			if (aw36515_keepstate_decouple_mode == 1) {//360 torch
				enableregval =
					aw36515_flash_read(AW36515_i2c_client,
						AW36515_REG_ENABLE);
				aw36515_flash_write(AW36515_i2c_client,
					AW36515_REG_ENABLE, (0x09|enableregval));
			} else{
				aw36515_flash_write(AW36515_i2c_client,
					AW36515_REG_ENABLE, 0x09);
			}
		}
	} else{
		if (aw36515_en_ch2 == AW36515_ENABLE_FLASH) {
			aw36515_flash_write(AW36515_i2c_client,
				AW36515_REG_ENABLE, 0x0E);
		} else{
			if (aw36515_keepstate_decouple_mode == 1) {//360 torch
				enableregval =
					aw36515_flash_read(AW36515_i2c_client,
						AW36515_REG_ENABLE);
				aw36515_flash_write(AW36515_i2c_client,
					AW36515_REG_ENABLE, (0x0A|enableregval));
			} else{
				aw36515_flash_write(AW36515_i2c_client,
					AW36515_REG_ENABLE, 0x0A);
			}
		}
	}

	return 0;
}

/* flashlight disable function */
static int aw36515_disable(void)
{
	return aw36515_flash_write(AW36515_i2c_client,
		AW36515_REG_ENABLE, 0);
}

/* set flashlight level */
static int aw36515_set_level(int channel,int lel)
{
	int level = 0;

	level = aw36515_verify_level(channel,lel);
	aw36515_para[channel].flashmode = 0;
	if (!aw36515_is_torch(channel,level)){
		aw36515_set_torch_brightness(
			channel,  aw36515_para[channel].duty_reg_code[level]);
	} else {
		aw36515_para[channel].flashmode = 1;
		aw36515_set_strobe_brightness(
			channel, aw36515_para[channel].duty_reg_code[level]);
	}
	return 0;
}

static int aw36515_set_scenario(int scenario)
{
	/* set decouple mode */
	aw36515_decouple_mode = scenario & FLASHLIGHT_SCENARIO_DECOUPLE_MASK;
	aw36515_keepstate_decouple_mode =
		scenario & FLASHLIGHT_SCENARIO_KEEPSTATE_DECOUPLE_MASK;
	return 0;
}

/* flashlight init */
static int aw36515_init(void)
{
	pr_info("%s\n", __func__);
	/* clear flashlight state */
	aw36515_en_ch1 = AW36515_DISABLE;
	aw36515_en_ch2 = AW36515_DISABLE;
	/* clear decouple mode */
	aw36515_decouple_mode = FLASHLIGHT_SCENARIO_COUPLE;
	aw36515_keepstate_decouple_mode = FLASHLIGHT_SCENARIO_KEEPSTATE_COUPLE;
	aw36515_pinctrl_set(AW36515_PINCTRL_PIN_HWEN,
		AW36515_PINCTRL_PINSTATE_HIGH);
	mdelay(AW36515_WAIT_TIME);
	aw36515_flash_write(AW36515_i2c_client, AW36515_REG_ENABLE, 0x00);
	aw36515_flash_write(AW36515_i2c_client, AW36515_REG_BOOST_CONFIG, 0x09);
	aw36515_flash_write(AW36515_i2c_client, AW36515_REG_TIMING_CONFIG, 0x1f);

	return 0;
}

/* flashlight uninit */
static int aw36515_uninit(void)
{
	/* clear flashlight state */
	aw36515_en_ch1 = AW36515_NONE;
	aw36515_en_ch2 = AW36515_NONE;
	aw36515_decouple_mode = FLASHLIGHT_SCENARIO_COUPLE;
	aw36515_keepstate_decouple_mode = FLASHLIGHT_SCENARIO_KEEPSTATE_COUPLE;
	aw36515_disable();
	aw36515_pinctrl_set(AW36515_PINCTRL_PIN_HWEN,
		AW36515_PINCTRL_PINSTATE_LOW);

	return 0;
}

/******************************************************************************
 * Timer and work queue
 *****************************************************************************/
static void aw36515_work_disable_ch1(struct work_struct *data)
{
	pr_debug("ht work queue callback\n");
	aw36515_disable();
}

static void aw36515_work_disable_ch2(struct work_struct *data)
{
	pr_debug("lt work queue callback\n");
	aw36515_disable();
}

static enum hrtimer_restart aw36515_timer_func_ch1(struct hrtimer *timer)
{
	schedule_work(&aw36515_work_ch1);
	return HRTIMER_NORESTART;
}

static enum hrtimer_restart aw36515_timer_func_ch2(struct hrtimer *timer)
{
	schedule_work(&aw36515_work_ch2);
	return HRTIMER_NORESTART;
}

static int aw36515_timer_start(int channel, ktime_t ktime)
{
	if (channel == AW36515_CHANNEL_CH1)
		hrtimer_start(&aw36515_timer_ch1, ktime, HRTIMER_MODE_REL);
	else if (channel == AW36515_CHANNEL_CH2)
		hrtimer_start(&aw36515_timer_ch2, ktime, HRTIMER_MODE_REL);
	else {
		pr_info("Error channel\n");
		return -1;
	}

	return 0;
}

static int aw36515_timer_cancel(int channel)
{
	if (channel == AW36515_CHANNEL_CH1)
		hrtimer_cancel(&aw36515_timer_ch1);
	else if (channel == AW36515_CHANNEL_CH2)
		hrtimer_cancel(&aw36515_timer_ch2);
	else {
		pr_info("Error channel\n");
		return -1;
	}

	return 0;
}

static int aw36515_get_hw_fault(int num)
{
	if (num == 1)
		return aw36515_flash_read(AW36515_i2c_client,
						AW36515_REG_FLAG1);
	else if (num == 2)
		return aw36515_flash_read(AW36515_i2c_client,
						AW36515_REG_FLAG2);

	pr_info("Error num\n");
	return 0;
}

static int aw36515_operate(int channel, int enable)
{
	ktime_t ktime;
	unsigned int s;
	unsigned int ns;

	/* setup enable/disable */
	if (channel == AW36515_CHANNEL_CH1) {
		aw36515_en_ch1 = enable;
		if (aw36515_en_ch1 && aw36515_para[channel].flashmode)
			aw36515_en_ch1 = AW36515_ENABLE_FLASH;
	} else if (channel == AW36515_CHANNEL_CH2) {
		aw36515_en_ch2 = enable;
		if (aw36515_en_ch2 && aw36515_para[channel].flashmode)
			aw36515_en_ch2 = AW36515_ENABLE_FLASH;
	} else {
		pr_info("Error channel\n");
		return -1;
	}

	/* decouple mode */
	if (aw36515_decouple_mode) {
		if (channel == AW36515_CHANNEL_CH1) {
			aw36515_en_ch2 = AW36515_DISABLE;
			aw36515_timeout_ms[AW36515_CHANNEL_CH2] = 0;
		} else if (channel == AW36515_CHANNEL_CH2) {
			aw36515_en_ch1 = AW36515_DISABLE;
			aw36515_timeout_ms[AW36515_CHANNEL_CH1] = 0;
		}
	}

	/* operate flashlight and setup timer */
	if ((aw36515_en_ch1 != AW36515_NONE) && (aw36515_en_ch2 != AW36515_NONE)) {
		if ((aw36515_en_ch1 == AW36515_DISABLE) &&
				(aw36515_en_ch2 == AW36515_DISABLE)) {
			aw36515_disable();
			aw36515_timer_cancel(AW36515_CHANNEL_CH1);
			aw36515_timer_cancel(AW36515_CHANNEL_CH2);
		} else {
			if (aw36515_timeout_ms[AW36515_CHANNEL_CH1] &&
				aw36515_en_ch1 != AW36515_DISABLE &&
				aw36515_para[AW36515_CHANNEL_CH1].flashmode) {
				s = aw36515_timeout_ms[AW36515_CHANNEL_CH1] /
					1000;
				ns = aw36515_timeout_ms[AW36515_CHANNEL_CH1] %
					1000 * 1000000;
				ktime = ktime_set(s, ns);
				aw36515_timer_start(AW36515_CHANNEL_CH1, ktime);
			}
			if (aw36515_timeout_ms[AW36515_CHANNEL_CH2] &&
				aw36515_en_ch2 != AW36515_DISABLE &&
				aw36515_para[AW36515_CHANNEL_CH2].flashmode) {
				s = aw36515_timeout_ms[AW36515_CHANNEL_CH2] /
					1000;
				ns = aw36515_timeout_ms[AW36515_CHANNEL_CH2] %
					1000 * 1000000;
				ktime = ktime_set(s, ns);
				aw36515_timer_start(AW36515_CHANNEL_CH2, ktime);
			}
			aw36515_enable(channel);
		}

		/* clear flashlight state */
		if ((aw36515_keepstate_decouple_mode == 0)
				|| (channel != AW36515_CHANNEL_CH1))
			aw36515_en_ch1 = AW36515_NONE;
		if ((aw36515_keepstate_decouple_mode == 0)
				|| (channel != AW36515_CHANNEL_CH2))
			aw36515_en_ch2 = AW36515_NONE;
	}

	return 0;
}

/******************************************************************************
 * Flashlight operations
 *****************************************************************************/
static unsigned int aw36515_current_to_reg(int channel, int current_ma)
{
	unsigned int regval;

	if (current_ma > aw36515_para[channel].max_flash_current)
		regval = 0xff;
	else if (current_ma == 0)
		regval = 0;
	else if (current_ma > aw36515_para[channel].max_torch_current)
		regval = (current_ma * 100 - 391) / 783;
	else
		regval = (current_ma * 100 - 98) / 196;

	return regval & 0xff;
}

static int aw36515_set_duty_current(int channel, int profile)
{
	struct flashlight_dev_para_struct *para = &aw36515_para[channel];
	struct project_current_config_struct *config;
	int i, current_ma;

	/* The base ABI does not name this vendor profile; stock accepts 0 or 1. */
	if ((unsigned int)profile >= AW36515_CHANNEL_NUM)
		return -EINVAL;
	config = &g_project_current_config[profile];
	para->duty_num = config->duty_num;

	for (i = 0; i < 30; i++) {
		if (i < config->duty_num) {
			current_ma = min(config->app_duty_current[i],
				config->hw_limit[1]);
			if (current_ma > para->max_torch_current &&
			    i < para->min_flash_duty)
				para->min_flash_duty = i;
			para->duty_reg_code[i] =
				aw36515_current_to_reg(channel, current_ma);
		} else {
			para->duty_reg_code[i] =
				para->duty_reg_code[config->duty_num - 1];
		}
	}

	return 0;
}

static int aw36515_ioctl(unsigned int cmd, unsigned long arg)
{
	struct flashlight_dev_arg *fl_arg;
	int channel;

	fl_arg = (struct flashlight_dev_arg *)arg;
	channel = fl_arg->channel;

	switch (cmd) {
	case FLASH_IOC_SET_TIME_OUT_TIME_MS:
		aw36515_timeout_ms[channel] = fl_arg->arg;
		break;
	case FLASH_IOC_SET_DUTY:
		aw36515_set_level(channel, fl_arg->arg);
		break;
	case FLASH_IOC_SET_SCENARIO:
		aw36515_set_scenario(fl_arg->arg);
		break;
	case FLASH_IOC_SET_ONOFF:
		aw36515_operate(channel, fl_arg->arg);
		break;
	case FLASH_IOC_GET_DUTY_NUMBER:
		channel = (channel == 0 ? 1 : 0);
		fl_arg->arg = g_project_current_config[channel].duty_num;
		break;
	case FLASH_IOC_GET_MAX_TORCH_DUTY:
		fl_arg->arg = aw36515_para[channel].min_flash_duty;
		break;
	case FLASH_IOC_GET_DUTY_CURRENT:
		fl_arg->arg = aw36515_verify_level(channel, fl_arg->arg);
		channel = (channel == 0 ? 1 : 0);
		fl_arg->arg = g_project_current_config[channel]
			.app_duty_current[fl_arg->arg];
		break;
	case FLASH_IOC_GET_HW_FAULT:
		fl_arg->arg = aw36515_get_hw_fault(1);
		break;
	case FLASH_IOC_GET_HW_FAULT2:
		fl_arg->arg = aw36515_get_hw_fault(2);
		break;
	case 0x14: /* vendor-specific duty table setup, recovered from stock */
		return aw36515_set_duty_current(channel, fl_arg->arg);
	case 0x15: { /* vendor-specific direct current_ma setting */
		int current_ma = min((int)fl_arg->arg,
			aw36515_para[channel].max_flash_current);
		unsigned int regval = aw36515_current_to_reg(channel, current_ma);

		fl_arg->arg = current_ma;
		aw36515_para[channel].flashmode =
			current_ma > aw36515_para[channel].max_torch_current;
		if (aw36515_para[channel].flashmode)
			aw36515_set_strobe_brightness(channel, regval);
		else
			aw36515_set_torch_brightness(channel, regval);
		break;
	}
	default:
		pr_info("No such command and arg(%d): (%d, %d)\n",
			channel, _IOC_NR(cmd), (int)fl_arg->arg);
		return -ENOTTY;
	}

	return 0;
}

static int aw36515_open(void)
{
	return 0;
}

static int aw36515_release(void)
{
	/* uninit chip and clear usage count */
	mutex_lock(&aw36515_mutex);
	use_count--;
	if (!use_count)
		aw36515_uninit();
	if (use_count < 0)
		use_count = 0;
	mutex_unlock(&aw36515_mutex);

	pr_info("Release: %d\n", use_count);

	return 0;
}

static int aw36515_set_driver(int set)
{
	int ret = 0;
	/* init chip and set usage count */
	mutex_lock(&aw36515_mutex);
	if (set) {
		if (!use_count)
			ret = aw36515_init();
		use_count++;
		pr_debug("Set driver: %d\n", use_count);
	} else {
		use_count--;
		if (!use_count)
			ret = aw36515_uninit();
		if (use_count < 0)
			use_count = 0;
		pr_debug("Unset driver: %d\n", use_count);
	}
	mutex_unlock(&aw36515_mutex);

	return 0;
}

static ssize_t aw36515_strobe_store(struct flashlight_arg arg)
{
	/* This stock sequence is confirmed by AArch64 disassembly at 0x8a1c0d0. */
	aw36515_set_driver(0);
	aw36515_set_level(arg.channel, arg.level);
	aw36515_enable(arg.channel);
	msleep(arg.dur);
	aw36515_disable();
	aw36515_set_driver(0);

	return 0;
}

static struct flashlight_operations aw36515_ops = {
	aw36515_open,
	aw36515_release,
	aw36515_ioctl,
	aw36515_strobe_store,
	aw36515_set_driver
};


/******************************************************************************
 * I2C device and driver
 *****************************************************************************/
static int aw36515_chip_init(struct aw36515_chip_data *chip)
{
	/* NOTE: Chip initialication move to "set driver" operation
	 * aw36515_init();
	 */

	return 0;
}

static int aw36515_i2c_probe(struct i2c_client *client,
	const struct i2c_device_id *id)
{
	struct aw36515_chip_data *chip;
	struct aw36515_platform_data *pdata = client->dev.platform_data;
	int chip_id, err;

	if (!i2c_check_functionality(client->adapter, I2C_FUNC_I2C))
		return -ENODEV;

	chip = kzalloc(sizeof(*chip), GFP_KERNEL);
	if (!chip)
		return -ENOMEM;
	chip->client = client;
	if (!pdata) {
		pdata = kzalloc(sizeof(*pdata), GFP_KERNEL);
		if (!pdata) {
			kfree(chip);
			return -ENOMEM;
		}
		chip->no_pdata = 1;
	}
	chip->pdata = pdata;
	i2c_set_clientdata(client, chip);
	AW36515_i2c_client = client;
	mutex_init(&chip->lock);
	INIT_WORK(&aw36515_work_ch1, aw36515_work_disable_ch1);
	INIT_WORK(&aw36515_work_ch2, aw36515_work_disable_ch2);
	hrtimer_init(&aw36515_timer_ch1, CLOCK_MONOTONIC, HRTIMER_MODE_REL);
	aw36515_timer_ch1.function = aw36515_timer_func_ch1;
	hrtimer_init(&aw36515_timer_ch2, CLOCK_MONOTONIC, HRTIMER_MODE_REL);
	aw36515_timer_ch2.function = aw36515_timer_func_ch2;
	aw36515_timeout_ms[AW36515_CHANNEL_CH1] = 100;
	aw36515_timeout_ms[AW36515_CHANNEL_CH2] = 100;
	aw36515_chip_init(chip);

	aw36515_pinctrl_set(AW36515_PINCTRL_PIN_HWEN,
		AW36515_PINCTRL_PINSTATE_HIGH);
	mdelay(AW36515_WAIT_TIME);
	chip_id = aw36515_flash_read(client, AW36515_REG_DEVICE_ID);
	aw36515_flash_write(client, AW36515_REG_ENABLE, 0);
	aw36515_pinctrl_set(AW36515_PINCTRL_PIN_HWEN,
		AW36515_PINCTRL_PINSTATE_LOW);
	pr_info("AW36515 device ID: 0x%x\n", chip_id & 0xffff);
	if ((chip_id & 0xffff) != 2) {
		err = -EFAULT;
		goto err_free;
	}

	err = flashlight_dev_register(AW36515_NAME, &aw36515_ops);
	if (err) {
		err = -EFAULT;
		goto err_free;
	}
	use_count = 0;

	return 0;

err_free:
	devm_pinctrl_put(aw36515_pinctrl);
	if (chip->no_pdata)
		kfree(chip->pdata);
	i2c_set_clientdata(client, NULL);
	kfree(chip);

	return err;
}

static int aw36515_i2c_remove(struct i2c_client *client)
{
	struct aw36515_chip_data *chip = i2c_get_clientdata(client);

	pr_info("Remove start.\n");
	/* flush work queue */
	flush_work(&aw36515_work_ch1);
	flush_work(&aw36515_work_ch2);
	/* unregister flashlight operations */
	flashlight_dev_unregister(AW36515_NAME);

	/* free resource */
	if (chip->no_pdata)
		kfree(chip->pdata);
	kfree(chip);

	pr_info("Remove done.\n");

	return 0;
}

static const struct i2c_device_id aw36515_i2c_id[] = {
	{AW36515_NAME, 0},
	{}
};
MODULE_DEVICE_TABLE(i2c, aw36515_i2c_id);

#ifdef CONFIG_OF
static const struct of_device_id aw36515_i2c_of_match[] = {
	{.compatible = AW36515_DTNAME_I2C},
	{},
};
MODULE_DEVICE_TABLE(of, aw36515_i2c_of_match);
#endif

static struct i2c_driver aw36515_i2c_driver = {
	.driver = {
		   .name = AW36515_NAME,
#ifdef CONFIG_OF
		   .of_match_table = aw36515_i2c_of_match,
#endif
		   },
	.probe = aw36515_i2c_probe,
	.remove = aw36515_i2c_remove,
	.id_table = aw36515_i2c_id,
};

/******************************************************************************
 * Platform device and driver
 *****************************************************************************/
static int aw36515_probe(struct platform_device *dev)
{
	int i = 0;

	pr_info("aw36515_platform_probe start.\n");
	/* init pinctrl */
	if (aw36515_pinctrl_init(dev)) {
		pr_info("Failed to init pinctrl.\n");
		return -1;
	}

	if (i2c_add_driver(&aw36515_i2c_driver)) {
		pr_info("Failed to add i2c driver.\n");
		return -1;
	}
	for(;i<AW36515_CHANNEL_NUM;i++){
		aw36515_para[i].min_flash_duty = 30;//must
		aw36515_para[i].flashmode = 0;//must
		aw36515_para[i].max_torch_current = 500;//config according to datasheet
		aw36515_para[i].max_flash_current = 2000;//config according to datasheet
		aw36515_para[i].duty_num = 0;//must
		memset(&aw36515_para[i].duty_reg_code[0], 0,
			sizeof(aw36515_para[i].duty_reg_code));
	}
	pr_info("%s done.\n", __func__);

	return 0;
}

static int aw36515_remove(struct platform_device *dev)
{
	pr_debug("Remove start.\n");

	i2c_del_driver(&aw36515_i2c_driver);
	pr_debug("Remove done.\n");

	return 0;
}

#ifdef CONFIG_OF
static const struct of_device_id aw36515_of_match[] = {
	{.compatible = AW36515_DTNAME},
	{},
};
MODULE_DEVICE_TABLE(of, aw36515_of_match);
#else
static struct platform_device aw36515_platform_device = {

		.name = AW36515_NAME,
		.id = 0,
		.dev = {}

};
MODULE_DEVICE_TABLE(platform, aw36515_platform_device);
#endif

static struct platform_driver aw36515_platform_driver = {
	.probe = aw36515_probe,
	.remove = aw36515_remove,
	.driver = {
		.name = AW36515_NAME,
		.owner = THIS_MODULE,
#ifdef CONFIG_OF
		.of_match_table = aw36515_of_match,
#endif
	},
};

static int __init flashlight_aw36515_init(void)
{
	int ret;

	pr_info("flashlight_aw36515_initInit start.\n");

#ifndef CONFIG_OF
	ret = platform_device_register(&aw36515_platform_device);
	if (ret) {
		pr_info("Failed to register platform device\n");
		return ret;
	}
#endif

	ret = platform_driver_register(&aw36515_platform_driver);
	if (ret) {
		pr_info("Failed to register platform driver\n");
		return ret;
	}

	pr_debug("Init done.\n");

	return 0;
}

static void __exit flashlight_aw36515_exit(void)
{
	pr_debug("Exit start.\n");

	platform_driver_unregister(&aw36515_platform_driver);

	pr_debug("Exit done.\n");
}

module_init(flashlight_aw36515_init);
module_exit(flashlight_aw36515_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Simon Wang <Simon-TCH.Wang@mediatek.com>");
MODULE_DESCRIPTION("MTK Flashlight AW36515 Driver");
