// SPDX-License-Identifier: GPL-2.0
/* Stock X663 Transsion USB-switch and DCP/RFC adapter support. */

#include <linux/delay.h>
#include <linux/gpio.h>
#include <linux/gpio/consumer.h>
#include <linux/of_gpio.h>
#include <linux/pinctrl/consumer.h>
#include <linux/platform_device.h>
#include <linux/power_supply.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/slab.h>
#include "mtk_charger_intf.h"
#include "mtk_charger_init.h"
#include <mt-plat/mtk_boot_common.h>

struct tran_usb_switch_data {
	struct device *dev;
	struct power_supply *psy;
	struct power_supply_desc desc;
	struct power_supply_config cfg;
	struct power_supply *chg_psy;
	struct notifier_block nb;
	void *reserved_b0[1];
	struct pinctrl *pinctrl;
	struct pinctrl_state *low1;
	struct pinctrl_state *high1;
	struct pinctrl_state *low2;
	struct pinctrl_state *high2;
	struct pinctrl_state *sda8;
	struct pinctrl_state *scl8;
	int rfc_scl8_gpio;
	int rfc_sda8_gpio;
	u8 dcp_ta_status;
	u32 technology;
	int ta_online;
	bool built_in_ic;
	bool built_in_ic_half;
};

_Static_assert(offsetof(struct tran_usb_switch_data, cfg) == 0x70,
	"stock usb_switch cfg offset");
_Static_assert(offsetof(struct tran_usb_switch_data, nb) == 0xa0,
	"stock usb_switch notifier offset");
_Static_assert(offsetof(struct tran_usb_switch_data, pinctrl) == 0xc0,
	"stock usb_switch pinctrl offset");
_Static_assert(offsetof(struct tran_usb_switch_data, dcp_ta_status) == 0x100,
	"stock usb_switch TA status offset");
_Static_assert(offsetof(struct tran_usb_switch_data, built_in_ic) == 0x10c,
	"stock usb_switch built-in flag offset");
_Static_assert(sizeof(struct tran_usb_switch_data) == 0x110,
	"stock usb_switch data size");

static enum power_supply_property usb_switch_properties[] = {
	POWER_SUPPLY_PROP_TECHNOLOGY,
};

static bool usb_switch_boot_allowed(void)
{
	unsigned int mode = get_boot_mode();

	return mode < 10 && (BIT(mode) & 0x311);
}

static int tran_usb_switch_parse_dt(struct tran_usb_switch_data *data)
{
	struct device_node *np = data->dev->of_node;
	int ret = 0;

	if (!usb_switch_boot_allowed())
		return 0;
	data->built_in_ic = of_property_read_bool(np, "switch_built_in_ic");
	data->built_in_ic_half = of_property_read_bool(np,
		"switch_built_in_ic_half");
	if (data->built_in_ic && !data->built_in_ic_half)
		return 0;
	data->pinctrl = devm_pinctrl_get(data->dev);
	if (IS_ERR(data->pinctrl))
		return -ENODEV;
	data->low1 = pinctrl_lookup_state(data->pinctrl,
		"dv2_usb_switch_gpio_low1");
	data->high1 = pinctrl_lookup_state(data->pinctrl,
		"dv2_usb_switch_gpio_high1");
	data->low2 = pinctrl_lookup_state(data->pinctrl,
		"dv2_usb_switch_gpio_low2");
	data->high2 = pinctrl_lookup_state(data->pinctrl,
		"dv2_usb_switch_gpio_high2");
	if (IS_ERR(data->low1) || IS_ERR(data->high1) ||
	    IS_ERR(data->low2) || IS_ERR(data->high2))
		return -ENODEV;
	if (!data->built_in_ic_half) {
		data->sda8 = pinctrl_lookup_state(data->pinctrl, "dv2_rfc_sda8");
		data->scl8 = pinctrl_lookup_state(data->pinctrl, "dv2_rfc_scl8");
		if (IS_ERR(data->sda8) || IS_ERR(data->scl8))
			return -ENODEV;
	}
	if (!data->built_in_ic) {
		data->rfc_scl8_gpio = of_get_named_gpio_flags(np,
			"rfc_scl8_gpio", 0, NULL);
		data->rfc_sda8_gpio = of_get_named_gpio_flags(np,
			"rfc_sda8_gpio", 0, NULL);
		if (data->rfc_scl8_gpio < 0 || data->rfc_sda8_gpio < 0)
			return -ENODEV;
	}
	return ret;
}

static int dv2_is_rfc_adapter(struct tran_usb_switch_data *data)
{
	struct charger_device *divider;
	int first, second;

	if (data->built_in_ic) {
		divider = get_charger_by_name("primary_divider_chg");
		if (IS_ERR_OR_NULL(divider))
			return -ENODEV;
		charger_dev_set_dp_dm(divider, DPDM_CTRL_0V, DPDM_CTRL_3_3V);
		mdelay(15);
		first = charger_dev_get_dp_dm(divider, false);
		charger_dev_set_dp_dm(divider, DPDM_CTRL_3_3V, DPDM_CTRL_3_3V);
		mdelay(15);
		second = charger_dev_get_dp_dm(divider, false);
	} else {
		if (gpio_request(data->rfc_sda8_gpio, "dcp_detect") < 0 ||
		    gpio_request(data->rfc_scl8_gpio, "dcp_detect") < 0)
			return -EFAULT;
		if (gpiod_direction_input(gpio_to_desc(data->rfc_sda8_gpio)) < 0 ||
		    gpiod_direction_output_raw(gpio_to_desc(data->rfc_scl8_gpio), 0) < 0)
			return -EFAULT;
		gpiod_set_raw_value(gpio_to_desc(data->rfc_scl8_gpio), 0);
		mdelay(15);
		first = gpiod_get_raw_value(gpio_to_desc(data->rfc_sda8_gpio));
		gpiod_set_raw_value(gpio_to_desc(data->rfc_scl8_gpio), 1);
		mdelay(15);
		second = gpiod_get_raw_value(gpio_to_desc(data->rfc_sda8_gpio));
		gpio_free(data->rfc_sda8_gpio);
		gpio_free(data->rfc_scl8_gpio);
	}
	return first != 0 || second == 0;
}

static void tran_usb_switch_select_low(struct tran_usb_switch_data *data)
{
	pinctrl_select_state(data->pinctrl, data->low1);
	pinctrl_select_state(data->pinctrl, data->low2);
}

static void tran_usb_switch_select_high(struct tran_usb_switch_data *data)
{
	pinctrl_select_state(data->pinctrl, data->high1);
	pinctrl_select_state(data->pinctrl, data->high2);
}

static int tran_usb_switch_ctl(struct tran_usb_switch_data *data, bool enable)
{
	struct charger_device *divider;
	struct charger_manager *info;
	int ret = 0;

	if (!data->built_in_ic && IS_ERR_OR_NULL(data->pinctrl))
		return -ENODEV;
	divider = get_charger_by_name("primary_divider_chg");
	if (data->built_in_ic && IS_ERR_OR_NULL(divider))
		return -ENODEV;
	if (!enable) {
		if (data->built_in_ic)
			charger_dev_set_dp_dm(divider, DPDM_CTRL_HZ, DPDM_CTRL_HZ);
		if (!data->built_in_ic || data->built_in_ic_half)
			tran_usb_switch_select_low(data);
		data->dcp_ta_status = 0;
		return 0;
	}

	if (!data->built_in_ic_half) {
		tran_usb_switch_select_high(data);
		if (data->built_in_ic)
			charger_dev_set_dp_dm(divider, DPDM_CTRL_3_3V,
				DPDM_CTRL_3_3V);
	} else if (data->built_in_ic) {
		tran_usb_switch_select_high(data);
		charger_dev_set_dp_dm(divider, DPDM_CTRL_3_3V, DPDM_CTRL_3_3V);
	}
	mdelay(20);
	ret = dv2_is_rfc_adapter(data);
	if (!ret) {
		if (!data->built_in_ic) {
			if (gpio_request(data->rfc_sda8_gpio, "dcp_detect") < 0 ||
			    gpio_request(data->rfc_scl8_gpio, "dcp_detect") < 0)
				return -EFAULT;
			gpiod_direction_output_raw(gpio_to_desc(data->rfc_sda8_gpio), 0);
			gpiod_direction_output_raw(gpio_to_desc(data->rfc_scl8_gpio), 0);
		} else {
			charger_dev_set_dp_dm(divider, DPDM_CTRL_3_3V,
				DPDM_CTRL_3_3V);
		}
		mdelay(19);
		if (!data->built_in_ic) {
			gpiod_direction_output_raw(gpio_to_desc(data->rfc_sda8_gpio), 1);
			gpiod_direction_output_raw(gpio_to_desc(data->rfc_scl8_gpio), 1);
			gpio_free(data->rfc_sda8_gpio);
			gpio_free(data->rfc_scl8_gpio);
		}
		mdelay(19);
		ret = dv2_is_rfc_adapter(data);
	}
	if (!ret) {
		data->dcp_ta_status = 0;
		if (data->built_in_ic)
			charger_dev_set_dp_dm(divider, DPDM_CTRL_HZ, DPDM_CTRL_HZ);
		if (!data->built_in_ic || data->built_in_ic_half)
			tran_usb_switch_select_low(data);
		return 0;
	}
	data->dcp_ta_status = 1;
	if (!data->built_in_ic) {
		pinctrl_select_state(data->pinctrl, data->sda8);
		pinctrl_select_state(data->pinctrl, data->scl8);
	}
	info = tran_get_pinfo();
	if (info) {
		info->hvdcp_tc30_arbitration_enabled = true;
		_wake_up_charger(info);
	}
	return 0;
}

static void tran_usb_switch_ctl_check(struct tran_usb_switch_data *data,
	int charger_type, bool online)
{
	if (!usb_switch_boot_allowed())
		return;
	if (charger_type != STANDARD_CHARGER) {
		tran_usb_switch_ctl(data, false);
		return;
	}
	tran_usb_switch_ctl(data, online);
	if (!data->dcp_ta_status)
		tran_usb_switch_ctl(data, false);
}

static int usb_switch_get_property(struct power_supply *psy,
	enum power_supply_property psp, union power_supply_propval *val)
{
	struct tran_usb_switch_data *data = power_supply_get_drvdata(psy);

	if (psp != POWER_SUPPLY_PROP_TECHNOLOGY)
		return -EINVAL;
	val->intval = data->technology;
	return 0;
}

static int usb_switch_set_property(struct power_supply *psy,
	enum power_supply_property psp, const union power_supply_propval *val)
{
	struct tran_usb_switch_data *data = power_supply_get_drvdata(psy);

	if (psp != POWER_SUPPLY_PROP_TECHNOLOGY)
		return -EINVAL;
	data->technology = val->intval;
	return 0;
}

static int usb_switch_psy_notifier_cb(struct notifier_block *nb,
	unsigned long event, void *data)
{
	struct tran_usb_switch_data *usb = container_of(nb,
		struct tran_usb_switch_data, nb);
	union power_supply_propval val;
	int ret;

	if (event != 0)
		return 1;
	if (IS_ERR_OR_NULL(usb->chg_psy))
		usb->chg_psy = power_supply_get_by_name("charger");
	if (IS_ERR_OR_NULL(usb->chg_psy))
		return 1;
	ret = power_supply_get_property(usb->chg_psy, POWER_SUPPLY_PROP_TYPE,
		&val);
	if (ret)
		return ret;
	if (val.intval == WIRELESS_CHARGER)
		return 0;
	if (val.intval == CHARGER_UNKNOWN) {
		if (usb->ta_online) {
			usb->ta_online = 0;
			tran_usb_switch_ctl_check(usb, CHARGER_UNKNOWN, false);
			power_supply_set_property(usb->chg_psy,
				POWER_SUPPLY_PROP_TECHNOLOGY,
				&(union power_supply_propval){
					.intval = usb->dcp_ta_status,
				});
		}
	} else if (!usb->ta_online) {
		usb->ta_online = 1;
		tran_usb_switch_ctl_check(usb, val.intval, true);
		power_supply_set_property(usb->chg_psy,
			POWER_SUPPLY_PROP_TECHNOLOGY, &(union power_supply_propval){
				.intval = usb->dcp_ta_status,
			});
	}
#ifdef CONFIG_TRAN_CHG_TYPE_DETECT_RETRY
	if (val.intval == NONSTANDARD_CHARGER)
		usb->ta_online = 0;
#endif
	if (val.intval == CHARGING_HOST)
		usb->ta_online = 0;
	return 0;
}

int dcp_reset_rfc(void)
{
	struct power_supply *psy;
	struct tran_usb_switch_data *data;

	psy = power_supply_get_by_name("usb_switch");
	if (IS_ERR_OR_NULL(psy))
		return 0;
	data = power_supply_get_drvdata(psy);
	if (IS_ERR_OR_NULL(data))
		return 0;
	return tran_usb_switch_ctl(data, false);
}

static int tran_usb_switch_probe(struct platform_device *pdev)
{
	struct tran_usb_switch_data *data;
	int ret;

	data = devm_kzalloc(&pdev->dev, sizeof(*data), GFP_KERNEL);
	if (!data)
		return -ENOMEM;
	data->dev = &pdev->dev;
	data->ta_online = 1;
	ret = tran_usb_switch_parse_dt(data);
	if (ret < 0)
		return -EIO;
	data->desc.name = "usb_switch";
	data->desc.type = POWER_SUPPLY_TYPE_MAINS;
	data->desc.properties = usb_switch_properties;
	data->desc.num_properties = ARRAY_SIZE(usb_switch_properties);
	data->desc.get_property = usb_switch_get_property;
	data->desc.set_property = usb_switch_set_property;
	data->cfg.of_node = pdev->dev.of_node;
	data->cfg.drv_data = data;
	data->psy = devm_power_supply_register(&pdev->dev, &data->desc,
		&data->cfg);
	if (IS_ERR(data->psy))
		return -EIO;
	data->nb.notifier_call = usb_switch_psy_notifier_cb;
	power_supply_reg_notifier(&data->nb);
	data->chg_psy = power_supply_get_by_name("charger");
	platform_set_drvdata(pdev, data);
	return 0;
}

static int tran_usb_switch_remove(struct platform_device *pdev)
{
	struct tran_usb_switch_data *data = platform_get_drvdata(pdev);

	power_supply_unreg_notifier(&data->nb);
	return 0;
}

static const struct of_device_id tran_usb_switch_of_match[] = {
	{ .compatible = "tran,usb_switch" },
	{ }
};
MODULE_DEVICE_TABLE(of, tran_usb_switch_of_match);

static struct platform_driver tran_usb_switch_driver = {
	.probe = tran_usb_switch_probe,
	.remove = tran_usb_switch_remove,
	.driver = {
		.name = "tran_usb_switch",
		.of_match_table = tran_usb_switch_of_match,
	},
};
module_platform_driver(tran_usb_switch_driver);

MODULE_DESCRIPTION("Transsion USB switch and DCP/RFC adapter driver");
MODULE_LICENSE("GPL");
