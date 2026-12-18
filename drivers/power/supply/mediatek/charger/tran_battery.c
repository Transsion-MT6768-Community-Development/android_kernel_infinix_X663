// SPDX-License-Identifier: GPL-2.0
/* Stock-compatible Transsion battery controls for X663. */

#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/err.h>
#include <linux/fs.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/pinctrl/consumer.h>
#include <linux/platform_device.h>
#include <linux/power_supply.h>
#include <linux/proc_fs.h>
#include <linux/uaccess.h>

#include <mtk_gauge_class.h>
#include <mt-plat/v1/mtk_battery.h>
#include <mt-plat/mtk_boot_common.h>
#include <mt-plat/mtk_thermal_monitor.h>

#include "../battery/mtk_battery_internal.h"
#include "mtk_charger_intf.h"
#include "tran_battery.h"

#define OTG_FTM_NAME "otg_ftm"
#define OTG_FTM_OTG_CMD 0x40046b0f
#define OTG_FTM_META_CMD 0x40046b10

static unsigned int charging_call_state;
static unsigned int capacity_test_mode;
static unsigned int otg_control;
static struct charger_device *primary_charger;
static struct pinctrl *tran_pinctrl;
static struct pinctrl_state *meta_gpio_init;
static struct pinctrl_state *meta_gpio_low;
static struct pinctrl_state *meta_gpio_high;
static struct pinctrl_state *otg_gpio_init;
static struct pinctrl_state *otg_gpio_low;
static struct pinctrl_state *otg_gpio_high;
static struct notifier_block tran_battery_nb;
static struct proc_dir_entry *tran_limit_current_dir;

static ssize_t show_battery_qmax(struct device *dev,
	struct device_attribute *attr, char *buf)
{
	return sprintf(buf, "%d\n", tran_Q_diff);
}

static ssize_t store_battery_qmax(struct device *dev,
	struct device_attribute *attr, const char *buf, size_t count)
{
	return count;
}

static ssize_t show_Charging_CallState(struct device *dev,
	struct device_attribute *attr, char *buf)
{
	return sprintf(buf, "%u\n", charging_call_state);
}

static ssize_t store_Charging_CallState(struct device *dev,
	struct device_attribute *attr, const char *buf, size_t count)
{
	kstrtouint(buf, 10, &charging_call_state);
	return count;
}

static ssize_t show_CHG_CAPACITY_TEST(struct device *dev,
	struct device_attribute *attr, char *buf)
{
	return sprintf(buf, "%u\n", capacity_test_mode);
}

static ssize_t store_CHG_CAPACITY_TEST(struct device *dev,
	struct device_attribute *attr, const char *buf, size_t count)
{
	struct charger_manager *info;
	unsigned int value;
	int ret;

	ret = kstrtouint(buf, 10, &value);
	if (ret)
		return count;

	capacity_test_mode = value;
	if (value == 6) {
		info = tran_get_pinfo();
		if (!IS_ERR(info) && info) {
			mtk_pe20_set_to_check_chr_type(info, true);
			mtk_pe_set_to_check_chr_type(info, true);
			mtk_hvdcp20_set_to_check_chr_type(info, true);
			mtk_tc30_set_to_check_chr_type(info, true);
		}
	}
	return count;
}

static ssize_t show_fg_coulomb(struct device *dev,
	struct device_attribute *attr, char *buf)
{
	return sprintf(buf, "%d\n", gauge_get_coulomb());
}

static ssize_t store_fg_coulomb(struct device *dev,
	struct device_attribute *attr, const char *buf, size_t count)
{
	return count;
}

static ssize_t show_Pump_Express_VCharger(struct device *dev,
	struct device_attribute *attr, char *buf)
{
	return sprintf(buf, "%u\n", battery_get_vbus());
}

static ssize_t store_Pump_Express_VCharger(struct device *dev,
	struct device_attribute *attr, const char *buf, size_t count)
{
	return count;
}

static ssize_t show_Pump_Express_ICharger(struct device *dev,
	struct device_attribute *attr, char *buf)
{
	return sprintf(buf, "%u\n", battery_get_bat_current_mA() / 10);
}

static ssize_t store_Pump_Express_ICharger(struct device *dev,
	struct device_attribute *attr, const char *buf, size_t count)
{
	return count;
}

static ssize_t show_tran_cam(struct device *dev,
	struct device_attribute *attr, char *buf)
{
	int temp = mtk_thermal_get_temp(9);

	if (temp == -1250040)
		temp = 0;
	return sprintf(buf, "%d\n", temp / 1000);
}

static ssize_t store_tran_cam(struct device *dev,
	struct device_attribute *attr, const char *buf, size_t count)
{
	return count;
}

bool get_temp_status(void)
{
	int temp = battery_get_bat_temperature();

	return temp != -127 && temp < 1;
}

static ssize_t show_tran_bat_temp(struct device *dev,
	struct device_attribute *attr, char *buf)
{
	return sprintf(buf, "%d\n", get_temp_status());
}

static ssize_t store_tran_bat_temp(struct device *dev,
	struct device_attribute *attr, const char *buf, size_t count)
{
	kstrtouint(buf, 10, &tran_bat_temp);
	return count;
}

static ssize_t show_tran_pcb_thermal(struct device *dev,
	struct device_attribute *attr, char *buf)
{
	return sprintf(buf,
		"Please: echo [num1,num2,num3,num4,num5] > pcb_thermal_debug\n"
		" Tpcb_step_one=%d,\n Tpcb_deal_curr_one=%d,\n"
		" Tpcb_step_two=%d,\n Tpcb_deal_curr_two=%d,\n"
		" Tmin_curr=%d,\n Tpcb_store_ok=%u,\n",
		pcb_debug_temp_step_one, pcb_debug_cur_step_one,
		pcb_debug_temp_step_two, pcb_debug_cur_step_two,
		pcb_debug_min_chg_cur, pcb_thermal_store_ok);
}

static ssize_t store_tran_pcb_thermal(struct device *dev,
	struct device_attribute *attr, const char *buf, size_t count)
{
	int fields;

	fields = sscanf(buf, "[%d,%d,%d,%d,%d]",
		&pcb_debug_temp_step_one, &pcb_debug_cur_step_one,
		&pcb_debug_temp_step_two, &pcb_debug_cur_step_two,
		&pcb_debug_min_chg_cur);
	if (fields == 5) {
		pcb_thermal_store_ok = true;
		if (jeita_t2_to_t3_chg_cur < 2000000 ||
		    pcb_debug_min_chg_cur >= 1000000) {
			if ((unsigned int)pcb_debug_min_chg_cur >> 8 < 3125)
				pcb_debug_min_chg_cur = 800000;
		} else {
			pcb_debug_min_chg_cur = 1000000;
		}
	} else {
		pcb_thermal_store_ok = false;
	}
	return count;
}

static ssize_t show_tran_set_current(struct device *dev,
	struct device_attribute *attr, char *buf)
{
	struct charger_manager *info = tran_get_pinfo();
	int input_current = -1;
	int charging_current = -1;

	if (!IS_ERR(info) && info) {
		input_current = info->chg1_data.input_current_limit;
		charging_current = info->chg1_data.charging_current_limit;
	}
	return sprintf(buf, "%d,%d \n", charging_current, input_current);
}

static ssize_t show_OTG_CTL(struct device *dev,
	struct device_attribute *attr, char *buf)
{
	return sprintf(buf, "%u\n", otg_control);
}

static ssize_t store_OTG_CTL(struct device *dev,
	struct device_attribute *attr, const char *buf, size_t count)
{
	unsigned int value;
	int ret;

	ret = kstrtouint(buf, 10, &value);
	if (ret)
		return count;

	if (get_boot_mode() != 0 || battery_get_uisoc() < 6)
		return count;

	if (value == 0)
		otg_control = 0;
	else if (value == 1)
		otg_control = 1;
	else
		otg_control = 2;

	tran_get_otg_state();
	if (otg_control == 1 && (tran_get_otg_state() & 1))
		charger_dev_enable_otg(primary_charger, true);
	else if (otg_control == 0)
		charger_dev_enable_otg(primary_charger, false);
	return count;
}

static DEVICE_ATTR(BATTERY_QMAX, 0664, show_battery_qmax, store_battery_qmax);
static DEVICE_ATTR(Charging_CallState, 0664,
	show_Charging_CallState, store_Charging_CallState);
static DEVICE_ATTR(CHG_CAPACITY_TEST, 0664,
	show_CHG_CAPACITY_TEST, store_CHG_CAPACITY_TEST);
static DEVICE_ATTR(fg_coulomb, 0664, show_fg_coulomb, store_fg_coulomb);
static DEVICE_ATTR(Pump_Express_VCharger, 0664,
	show_Pump_Express_VCharger, store_Pump_Express_VCharger);
static DEVICE_ATTR(Pump_Express_ICharger, 0664,
	show_Pump_Express_ICharger, store_Pump_Express_ICharger);
static DEVICE_ATTR(tran_cam, 0664, show_tran_cam, store_tran_cam);
static DEVICE_ATTR(tran_bat_temp, 0664,
	show_tran_bat_temp, store_tran_bat_temp);
static DEVICE_ATTR(pcb_thermal_debug, 0664,
	show_tran_pcb_thermal, store_tran_pcb_thermal);
static DEVICE_ATTR(tran_set_current, 0664, show_tran_set_current, NULL);
static DEVICE_ATTR(OTG_CTL, 0664, show_OTG_CTL, store_OTG_CTL);

int tran_sw_close_otg(struct charger_device *chg_dev)
{
	if (otg_control == 0 && get_boot_mode() == 0) {
		charger_dev_enable_otg(chg_dev, false);
		return 1;
	}
	return 0;
}

noinline void tran_bat_5per_close_otg(struct charger_device *chg_dev)
{
	if (get_boot_mode() == 0 && charger_dev_get_boost_status(chg_dev) == 1) {
		charger_dev_enable_otg(chg_dev, false);
		charger_dev_enable(chg_dev, true);
	}
}

int tran_usb_5per_close_otg(struct charger_device *chg_dev)
{
	int threshold = otg_control == 2 ? 30 : 5;

	if (battery_get_uisoc() <= threshold && battery_get_uisoc() != 0 &&
	    get_boot_mode() == 0) {
		charger_dev_enable_otg(chg_dev, false);
		return 1;
	}
	return 0;
}

#ifdef CONFIG_TRAN_CHARGER_AGING_SUPPORT
void tran_ctl_aging_capacity(struct charger_device *chg_dev, bool enable)
{
	static bool capacity_test_complete;
	bool charge_enable;

	if (capacity_test_mode == 2 || tran_is_aging_mode == 1) {
		if (battery_get_uisoc() < 75) {
			if (battery_get_uisoc() < 71) {
				charge_enable = true;
				capacity_test_complete = false;
			} else {
				charge_enable = !capacity_test_complete;
			}
		} else {
			charge_enable = false;
			capacity_test_complete = true;
		}
		charger_dev_enable(chg_dev, charge_enable);
		charger_dev_enable_hz(chg_dev, !charge_enable);
		return;
	}

	if (capacity_test_mode == 6) {
		charger_dev_enable(chg_dev, true);
		charger_dev_enable_hz(chg_dev, false);
		return;
	}
	if (capacity_test_mode == 5) {
		charger_dev_enable(chg_dev, false);
		charger_dev_enable_hz(chg_dev, true);
		return;
	}
	if (capacity_test_mode != 4) {
		capacity_test_complete = false;
		charger_dev_enable(chg_dev, enable);
		return;
	}

	if (battery_get_uisoc() < 100) {
		if (battery_get_uisoc() < 61) {
			charge_enable = true;
			capacity_test_complete = false;
		} else {
			charge_enable = !capacity_test_complete;
		}
	} else {
		charge_enable = false;
		capacity_test_complete = true;
	}
	charger_dev_enable(chg_dev, charge_enable);
	charger_dev_enable_hz(chg_dev, !charge_enable);
}
#endif

static int tran_5per_close_otg_callback(struct notifier_block *nb,
	unsigned long event, void *data)
{
	struct power_supply *psy = data;
	struct charger_device *chg_dev;
	union power_supply_propval value;
	int ret;

	chg_dev = get_charger_by_name("primary_chg");
	if (!chg_dev)
		return -1;
	if (strcmp(psy->desc->name, "battery"))
		return 0;

	ret = psy->desc->get_property(psy, POWER_SUPPLY_PROP_CAPACITY, &value);
	if (ret)
		return 0;
	if (value.intval < 6 && otg_control == 1)
		tran_bat_5per_close_otg(chg_dev);
	if (value.intval <= 30 && otg_control == 2)
		tran_bat_5per_close_otg(chg_dev);
	return 0;
}

void *get_switch_device(void)
{
	struct power_supply *psy;

	psy = power_supply_get_by_name("usb_switch");
	if (psy && !IS_ERR(psy))
		return power_supply_get_drvdata(psy);
	return NULL;
}

static ssize_t limit_current_write(struct file *file,
	const char __user *user_buf, size_t count, loff_t *ppos)
{
	char *buf;
	int ret;

	buf = kmalloc(count + 1, GFP_KERNEL);
	if (!buf)
		return -ENOMEM;
	ret = copy_from_user(buf, user_buf, count);
	if (ret) {
		memset(buf + count - ret, 0, ret);
		kfree(buf);
		return -EFAULT;
	}
	buf[count] = 0;
	ret = kstrtoint(buf, 10, &tran_force_current_ma);
	kfree(buf);
	return ret ? -EINVAL : count;
}

static const struct file_operations tran_limit_current_ops = {
	.write = limit_current_write,
};

static long otg_ftm_ioctl(struct file *file, unsigned int cmd,
	unsigned long arg)
{
	int value = 0;
	int ret;

	if (cmd == OTG_FTM_OTG_CMD) {
		ret = copy_from_user(&value, (void __user *)arg, sizeof(value));
		if (tran_pinctrl && !IS_ERR(tran_pinctrl) &&
		    otg_gpio_low && !IS_ERR(otg_gpio_low) &&
		    otg_gpio_high && !IS_ERR(otg_gpio_high)) {
			if (value == 1)
				pinctrl_select_state(tran_pinctrl, otg_gpio_high);
			else if (value == 0)
				pinctrl_select_state(tran_pinctrl, otg_gpio_low);
		}
		return ret;
	}
	if (cmd == OTG_FTM_META_CMD) {
		ret = copy_from_user(&value, (void __user *)arg, sizeof(value));
		if (tran_pinctrl && !IS_ERR(tran_pinctrl) &&
		    meta_gpio_low && !IS_ERR(meta_gpio_low) &&
		    meta_gpio_high && !IS_ERR(meta_gpio_high)) {
			if (value == 1)
				pinctrl_select_state(tran_pinctrl, meta_gpio_high);
			else if (value == 0)
				pinctrl_select_state(tran_pinctrl, meta_gpio_low);
		}
		return ret;
	}
	return -1;
}

static int otg_ftm_open(struct inode *inode, struct file *file)
{
	return 0;
}

static int otg_ftm_release(struct inode *inode, struct file *file)
{
	return 0;
}

static const struct file_operations otg_ftm_fops = {
	.unlocked_ioctl = otg_ftm_ioctl,
	.open = otg_ftm_open,
	.release = otg_ftm_release,
};

static dev_t otg_ftm_devt;
static struct cdev *otg_ftm_cdev;
static struct class *otg_ftm_class;

static noinline void otg_ftm_init(void)
{
	int ret;

	ret = alloc_chrdev_region(&otg_ftm_devt, 0, 1, OTG_FTM_NAME);
	if (ret < 0)
		return;
	otg_ftm_cdev = cdev_alloc();
	if (!otg_ftm_cdev)
		goto unregister_devt;
	otg_ftm_cdev->ops = &otg_ftm_fops;
	ret = cdev_add(otg_ftm_cdev, otg_ftm_devt, 1);
	if (ret < 0)
		goto delete_cdev;
	otg_ftm_class = class_create(THIS_MODULE, OTG_FTM_NAME);
	if (IS_ERR(otg_ftm_class))
		goto delete_cdev;
	if (!IS_ERR(device_create(otg_ftm_class, NULL, otg_ftm_devt, NULL,
				  OTG_FTM_NAME)))
		return;
	class_destroy(otg_ftm_class);

delete_cdev:
	cdev_del(otg_ftm_cdev);
unregister_devt:
	unregister_chrdev_region(otg_ftm_devt, 1);
}

static int tran_battery_probe(struct platform_device *pdev)
{
	device_create_file(&pdev->dev, &dev_attr_BATTERY_QMAX);
	device_create_file(&pdev->dev, &dev_attr_Charging_CallState);
	device_create_file(&pdev->dev, &dev_attr_CHG_CAPACITY_TEST);
	device_create_file(&pdev->dev, &dev_attr_fg_coulomb);
	device_create_file(&pdev->dev, &dev_attr_Pump_Express_VCharger);
	device_create_file(&pdev->dev, &dev_attr_Pump_Express_ICharger);
	device_create_file(&pdev->dev, &dev_attr_tran_cam);
	device_create_file(&pdev->dev, &dev_attr_tran_bat_temp);
	device_create_file(&pdev->dev, &dev_attr_pcb_thermal_debug);
	device_create_file(&pdev->dev, &dev_attr_tran_set_current);
	device_create_file(&pdev->dev, &dev_attr_OTG_CTL);

	primary_charger = get_charger_by_name("primary_chg");
	if (!primary_charger)
		chr_err("%s: primary charger not found\n", __func__);

	tran_pinctrl = devm_pinctrl_get(&pdev->dev);
	if (!IS_ERR(tran_pinctrl)) {
		meta_gpio_init = pinctrl_lookup_state(tran_pinctrl,
			"meta_gpio_init");
		meta_gpio_low = pinctrl_lookup_state(tran_pinctrl,
			"meta_gpio_low");
		meta_gpio_high = pinctrl_lookup_state(tran_pinctrl,
			"meta_gpio_high");
		otg_gpio_init = pinctrl_lookup_state(tran_pinctrl,
			"otg_gpio_init");
		otg_gpio_low = pinctrl_lookup_state(tran_pinctrl,
			"otg_gpio_low");
		otg_gpio_high = pinctrl_lookup_state(tran_pinctrl,
			"otg_gpio_high");
	}

	otg_ftm_init();
	tran_battery_nb.notifier_call = tran_5per_close_otg_callback;
	power_supply_reg_notifier(&tran_battery_nb);
	return 0;
}

static const struct of_device_id tran_battery_of_match[] = {
	{ .compatible = "tran,chg_fun" },
	{ }
};

static struct platform_driver tran_battery_driver = {
	.probe = tran_battery_probe,
	.driver = {
		.name = "tran_battery",
		.of_match_table = tran_battery_of_match,
	},
};

static int __init tran_battery_driver_init(void)
{
	int ret;

	ret = platform_driver_register(&tran_battery_driver);
	if (ret)
		return ret;

	tran_limit_current_dir = proc_mkdir("tran_chg_limit_current", NULL);
	if (!tran_limit_current_dir)
		return -ENOMEM;
	proc_create("limit_current", 0444, tran_limit_current_dir,
		&tran_limit_current_ops);
	return 0;
}

static void __exit tran_battery_driver_exit(void)
{
	platform_driver_unregister(&tran_battery_driver);
}

module_init(tran_battery_driver_init);
module_exit(tran_battery_driver_exit);

MODULE_DESCRIPTION("Transsion X663 battery control driver");
MODULE_LICENSE("GPL");
