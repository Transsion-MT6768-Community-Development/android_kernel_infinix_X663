// SPDX-License-Identifier: GPL-2.0
/* Stock-compatible Transsion battery aging support for X663. */

#include <linux/device.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/platform_device.h>

#include <mt-plat/v1/mtk_battery.h>
#include <mtk_gauge_class.h>
#include "../battery/mtk_battery_internal.h"
#include "tran_aging.h"
#include "tran_aging_table.h"

#define AGING_EVENT_FG 0
#define AGING_EVENT_ESTIMATE 1
#define AGING_EVENT_CALCULATE 2
#define AGING_EVENT_PLUG_RESET 3

int tran_Q_diff;
int tran_aging_charger_type;

static int tran_aging_debug;
static int tran_is_aging_mode;
static int aging_module = -1;
static int aging_previous_soc = -1;
static int aging_previous_coulomb;
static int aging_previous_fg;
static int aging_fg;
static int aging_fg_over_5000;
static int aging_accumulated_soc;
static int aging_accumulated_car;
static int aging_start_soc;
static int aging_calculate;
static int aging_reset;
static int aging_plug_times;
static int tran_aging_rate = 1000;
static struct platform_device *tran_aging_pdev;

static noinline void aging_uevent(struct platform_device *pdev, int event)
{
	char *envp[2];
	int ret;

	envp[1] = NULL;
	if (!pdev) {
		if (tran_aging_debug > 1)
			pr_info("aging_uevent pdev is null !!!\n");
		return;
	}

	switch (event) {
	case AGING_EVENT_FG:
		envp[0] = "BAT_AGING=1";
		break;
	case AGING_EVENT_ESTIMATE:
		envp[0] = "BAT_ESTIMATE=1";
		break;
	case AGING_EVENT_CALCULATE:
		envp[0] = "BAT_CALCULATE=1";
		break;
	case AGING_EVENT_PLUG_RESET:
		envp[0] = "BAT_PLUG_RESET=1";
		break;
	default:
		if (tran_aging_debug > 1)
			pr_info("phone master aging_uevent is default!!!\n");
		return;
	}

	if (tran_aging_debug > 1)
		pr_info("aging_uevent !!!i=%d env = %s\n", event, envp[0]);
	ret = kobject_uevent_env(&pdev->dev.kobj, KOBJ_CHANGE, envp);
	if (ret && tran_aging_debug > 1)
		pr_info("aging_uevent: kobject_uevent_fail, ret=%d\n", ret);
}

void battery_fg_aging(int temperature, int soc, int coulomb)
{
	int delta;
	int qmax_98;
	int rate;

	if (!tran_aging_pdev) {
		if (tran_aging_debug > 1)
			pr_info("tran_aging_pdev is null\n");
		return;
	}

	delta = aging_previous_fg - coulomb;
	tran_aging_rate = 0;
	if (delta > 0) {
		aging_fg = delta;
		if (tran_aging_debug > 1)
			pr_info("phone master aging_fg = %d\n", aging_fg);
		if (aging_fg < 5001)
			aging_uevent(tran_aging_pdev, AGING_EVENT_FG);
		else
			aging_fg_over_5000 = 1;
	}
	if (tran_aging_debug > 1)
		pr_info("phone master g_aging_fg = %d\n", aging_fg);

	aging_previous_fg = coulomb;
	if (aging_accumulated_soc + soc < 71) {
		if (tran_aging_debug > 1)
			pr_info("aging soc window: soc=%d accumulated=%d low=%d high=%d\n",
				soc, aging_accumulated_soc, 10, 60);
		return;
	}

	if ((unsigned int)(temperature - 20) > 35) {
		aging_accumulated_car = 0;
		aging_accumulated_soc = 0;
		aging_start_soc = 0;
		if (tran_aging_debug > 1)
			pr_info("aging temperature is invalid: %d\n", temperature);
		return;
	}

	if (tran_aging_charger_type != 0) {
		aging_accumulated_car = 0;
		aging_accumulated_soc = 0;
		aging_start_soc = 0;
		if (tran_aging_debug > 1)
			pr_info("charger exists, reset aging accumulation\n");
		return;
	}

	if ((unsigned int)(soc - 10) > 80) {
		aging_accumulated_car = 0;
		aging_accumulated_soc = 0;
		aging_start_soc = 0;
		if (tran_aging_debug > 1)
			pr_info("aging soc is invalid: %d\n", soc);
		return;
	}

	if (aging_start_soc == 0)
		aging_start_soc = soc;

	if (tran_aging_debug > 1)
		pr_info("aging start soc = %d\n", aging_start_soc);
	if (aging_previous_coulomb - coulomb > 0 && soc < aging_start_soc)
		aging_accumulated_car += aging_previous_coulomb - coulomb;
	if (tran_aging_debug > 1)
		pr_info("aging accumulated car = %d\n", aging_accumulated_car);

	if (aging_previous_soc != -1 && aging_previous_soc - soc != 0 &&
	    soc <= aging_previous_soc && soc < aging_start_soc)
		aging_accumulated_soc += aging_previous_soc - soc;
	aging_previous_soc = soc;
	aging_previous_coulomb = coulomb;

	if (tran_aging_debug > 1)
		pr_info("aging accumulated soc = %d\n", aging_accumulated_soc);
	if (aging_accumulated_soc < 61)
		return;

	qmax_98 = (tran_Q_diff * 980) / 1000;
	rate = 0;
	if (qmax_98 != 0)
		rate = (aging_accumulated_car * 1000) / qmax_98;
	tran_aging_rate = rate / 6;
	if (tran_aging_rate > 1000)
		tran_aging_rate = 1000;
	if (tran_aging_rate < 951 && aging_fg_over_5000 == 1)
		tran_aging_rate += 20;

	if (tran_aging_debug > 1)
		pr_info("phone master car=%d aging rate=%d\n",
			aging_accumulated_car, tran_aging_rate);
	aging_uevent(tran_aging_pdev, AGING_EVENT_ESTIMATE);
	aging_accumulated_soc = 0;
	aging_accumulated_car = 0;
}

static ssize_t show_aging_fg(struct device *dev,
	struct device_attribute *attr, char *buf)
{
	if (tran_aging_debug > 1)
		pr_info("show_aging_fg = %d\n", aging_fg);
	return sprintf(buf, "%d\n", aging_fg);
}

static ssize_t store_aging_fg(struct device *dev,
	struct device_attribute *attr, const char *buf, size_t count)
{
	if (tran_aging_debug > 1)
		pr_info("store_aging_fg\n");
	return count;
}

static ssize_t show_estimate_rate(struct device *dev,
	struct device_attribute *attr, char *buf)
{
	if (tran_aging_debug > 1)
		pr_info("show_estimate_rate = %d\n", tran_aging_rate);
	return sprintf(buf, "%d\n", tran_aging_rate);
}

static ssize_t store_estimate_rate(struct device *dev,
	struct device_attribute *attr, const char *buf, size_t count)
{
	if (tran_aging_debug > 1)
		pr_info("store_estimate_rate\n");
	return count;
}

static ssize_t show_aging_calculate(struct device *dev,
	struct device_attribute *attr, char *buf)
{
	if (tran_aging_debug > 1)
		pr_info("show_aging_calculate = %d\n", aging_calculate);
	return sprintf(buf, "%d\n", aging_calculate);
}

static ssize_t store_aging_calculate(struct device *dev,
	struct device_attribute *attr, const char *buf, size_t count)
{
	unsigned long long value = 0;
	unsigned int input;

	aging_calculate = 0;
	if (!buf || !count)
		return count;

	if (tran_aging_debug > 1)
		pr_info("store_aging_calculate buf is %s\n", buf);
	kstrtoull(buf, 10, &value);
	input = (unsigned int)value;
	if (input <= 500)
		aging_calculate = tran_aging_table[aging_module][input];
	else
		aging_calculate = tran_aging_table[aging_module]
			[499 - (input - 500) / 5];

	if (tran_aging_debug > 1)
		pr_info("aging_calculate = %d\n", aging_calculate);
	aging_uevent(tran_aging_pdev, AGING_EVENT_CALCULATE);
	return count;
}

static ssize_t show_aging_reset(struct device *dev,
	struct device_attribute *attr, char *buf)
{
	if (tran_aging_debug > 1)
		pr_info("show_aging_reset = %d\n", aging_reset);
	return sprintf(buf, "%d\n", aging_reset);
}

static ssize_t store_aging_reset(struct device *dev,
	struct device_attribute *attr, const char *buf, size_t count)
{
	unsigned long long value = 0;
	unsigned int input;
	unsigned int remaining;
	int low;
	int high;
	int mid;
	int result;
	int current_value;

	aging_reset = 0;
	if (!buf || !count)
		return count;

	if (tran_aging_debug > 1)
		pr_info("store_aging_reset buf is %s\n", buf);
	kstrtoull(buf, 10, &value);
	input = (unsigned int)value;
	current_value = tran_aging_table[aging_module][499];
	if (input < current_value) {
		aging_reset = (current_value - input) * 5 + 500;
		goto notify;
	}

	low = 0;
	high = 499;
	mid = 249;
	remaining = 500;
	current_value = tran_aging_table[aging_module][mid];
	for (;;) {
		result = mid;
		if (current_value <= input)
			result = low;
		if (input <= current_value) {
			low = result;
			mid = high;
		}
		high = mid;
		mid = low + high;
		if (mid < 0)
			mid++;
		mid >>= 1;
		if (tran_aging_debug > 1)
			pr_info("aging_find_list low=%d mid=%d high=%d\n",
				low, mid, high);
		current_value = tran_aging_table[aging_module][mid];
		if (current_value <= input) {
			if (current_value == input) {
				result = mid;
				break;
			}
		} else if (input <= tran_aging_table[aging_module][mid + 1]) {
			result = mid;
			break;
		}

		result = -1;
		if (remaining < 2)
			break;
		remaining--;
		if (high <= low)
			break;
	}
	aging_reset = result;

notify:
	if (tran_aging_debug > 1)
		pr_info("aging reset = %d\n", aging_reset);
	aging_uevent(tran_aging_pdev, AGING_EVENT_PLUG_RESET);
	return count;
}

static ssize_t show_plug_times(struct device *dev,
	struct device_attribute *attr, char *buf)
{
	if (tran_aging_debug > 1)
		pr_info("show_plug_times = %d\n", aging_plug_times);
	return sprintf(buf, "%d\n", aging_plug_times);
}

static ssize_t store_plug_times(struct device *dev,
	struct device_attribute *attr, const char *buf, size_t count)
{
	if (tran_aging_debug > 1)
		pr_info("store_plug_times\n");
	return count;
}

static DEVICE_ATTR(AGING_FG, 0664, show_aging_fg, store_aging_fg);
static DEVICE_ATTR(ESTIMATE_RATE, 0664,
	show_estimate_rate, store_estimate_rate);
static DEVICE_ATTR(AGING_CALCULATE, 0664,
	show_aging_calculate, store_aging_calculate);
static DEVICE_ATTR(AGING_RESET, 0664, show_aging_reset, store_aging_reset);
static DEVICE_ATTR(PLUG_TIMES, 0664, show_plug_times, store_plug_times);

static int tran_aging_probe(struct platform_device *pdev)
{
	const char *property;
	int ret;

	if (tran_aging_debug > 1)
		pr_info("phone_master ******** tran_aging_probe!! ********\n");
	if (!pdev) {
		if (tran_aging_debug > 0)
			pr_info("tran_aging_probe pdev is null\n");
		return -ENOMEM;
	}

	device_create_file(&pdev->dev, &dev_attr_AGING_FG);
	device_create_file(&pdev->dev, &dev_attr_ESTIMATE_RATE);
	device_create_file(&pdev->dev, &dev_attr_AGING_CALCULATE);
	device_create_file(&pdev->dev, &dev_attr_AGING_RESET);
	device_create_file(&pdev->dev, &dev_attr_PLUG_TIMES);

	property = NULL;
	switch (fg_cust_data.aging_sel) {
	case 0:
		property = "battery_aging_module0";
		break;
	case 1:
		property = "battery_aging_module1";
		break;
	case 2:
		property = "battery_aging_module2";
		break;
	case 3:
		property = "battery_aging_module3";
		break;
	default:
		break;
	}

	if (!property) {
		aging_module = 0;
		if (tran_aging_debug > 1)
			pr_info("Get tran_aging_parse_dt default failed\n");
		goto out;
	}

	ret = of_property_read_u32(pdev->dev.of_node, property, &aging_module);
	if (ret < 0) {
		aging_module = 0;
		if (tran_aging_debug > 1)
			pr_info("Get battery_aging_module failed\n");
		goto out;
	}
	if (tran_aging_debug > 1)
		pr_info("Get battery_aging_module = %d\n", aging_module);

out:
	tran_aging_pdev = pdev;
	return 0;
}

static const struct of_device_id tran_aging_of_match[] = {
	{ .compatible = "tran,chg_aging" },
	{ }
};

static struct platform_driver tran_aging_driver = {
	.probe = tran_aging_probe,
	.driver = {
		.name = "tran_battery_aging",
		.of_match_table = tran_aging_of_match,
	},
};

static int __init tran_aging_driver_init(void)
{
	int ret;

	ret = platform_driver_register(&tran_aging_driver);
	if (tran_aging_debug > 1) {
		if (ret)
			pr_info("tran_aging_driver_init fail: %d\n", ret);
		else
			pr_info("phone_master [tran_aging_driver_init] done\n");
	}
	return ret;
}

static void __exit tran_aging_driver_exit(void)
{
	platform_driver_unregister(&tran_aging_driver);
}

module_init(tran_aging_driver_init);
module_exit(tran_aging_driver_exit);

static int __init aging_mode_setup(char *str)
{
	if (!str)
		return 0;

	tran_is_aging_mode = *str - '0';
	if (bat_get_debug_level() > 2)
		pr_info("[aging_mode_setup] tran_is_aging_mode = %d\n",
			tran_is_aging_mode);
	return 1;
}
__setup("tran_aging_mode=", aging_mode_setup);

static int __init rtc_status_setup(char *str)
{
	if (!str)
		return 0;

	if (tran_aging_debug > 1)
		pr_info("rtc_status_setup: %s\n", str);
	aging_plug_times = *str - '0';
	return 1;
}
__setup("rtc_flag_write=", rtc_status_setup);

MODULE_DESCRIPTION("Transsion X663 battery aging driver");
MODULE_LICENSE("GPL");
