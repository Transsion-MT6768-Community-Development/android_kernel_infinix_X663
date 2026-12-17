// SPDX-License-Identifier: GPL-2.0
/* Stock X663 Chipone and Silead detection and vendor operations. */

#include "tran_fp_main.h"
#include <linux/fb.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>

extern struct mt_chip_conf tran_chip_config;

int tran_fp_spi_transfer(struct mt_chip_conf *mcc, u32 flags,
	const void *tx_buf, void *rx_buf, u32 len,
	const void *tx_buf2, void *rx_buf2, u32 len2, u32 speed2)
{
	struct spi_transfer xfer[2] = { };
	struct spi_message msg;
	struct spi_device *spi = g_tran_fp_datap->tran_fp_dev;

	(void)flags;
	spi->controller_data = mcc;
	spi_message_init(&msg);
	xfer[0].tx_buf = tx_buf;
	xfer[0].rx_buf = rx_buf;
	xfer[0].len = len;
	spi_message_add_tail(&xfer[0], &msg);
	if (tx_buf2 || rx_buf2) {
		xfer[1].tx_buf = tx_buf2;
		xfer[1].rx_buf = rx_buf2;
		xfer[1].len = len2;
		xfer[1].speed_hz = speed2;
		spi_message_add_tail(&xfer[1], &msg);
	}
	return spi_sync(spi, &msg);
}

static int cf_spi_transfer(u64 *id, u64 *id2)
{
	u8 tx[16] = { 0 };
	u8 rx[16] = { 0 };
	int retry, ret;

	g_tran_fp_datap->reset(g_tran_fp_datap, 2000, 5000);
	for (retry = 0; retry < 5; retry++) {
		memset(tx, 0, sizeof(tx));
		memset(rx, 0, sizeof(rx));
		tx[0] = 0x55;
		tx[1] = 0x08;
		ret = tran_fp_spi_transfer(&tran_chip_config, 0x50,
			tx, rx, 6, NULL, NULL, 0, 0);
		if (ret)
			continue;
		memset(tx, 0, sizeof(tx));
		memset(rx, 0, sizeof(rx));
		ret = tran_fp_spi_transfer(&tran_chip_config, 0x50,
			tx, rx, 7, NULL, NULL, 0, 0);
		if (!ret && rx[1] >= 0x71 && rx[1] <= 0x73)
			break;
	}
	memcpy(id, rx, sizeof(*id));
	memcpy(id2, rx + 8, sizeof(*id2));
	return 0;
}

static int sif_spi_transfer(u32 *id)
{
	u8 buf[16] = { 0 };
	int ret;

	g_tran_fp_datap->reset(g_tran_fp_datap, 5000, 3000);
	buf[0] = 0xfc;
	ret = tran_fp_spi_transfer(&tran_chip_config, 0x50,
		buf, buf, 7, NULL, NULL, 0, 0);
	if (ret < 0)
		return ret;
	*id = (u32)buf[2] | ((u32)buf[3] << 8) |
		((u32)buf[4] << 16) | ((u32)buf[5] << 24);
	return 0;
}

static int cf_fp_irq_init(void)
{
	return 0;
}

static int cf_proc_init(struct tran_fp_data *tran_fp_dev);

static int cf_proc_deinit(struct tran_fp_data *tran_fp_dev)
{
	if (tran_fp_dev->pde) {
		proc_remove(tran_fp_dev->pde);
		tran_fp_dev->pde = NULL;
	}
	return 0;
}

static int sif_fp_irq_init(void)
{
	return 0;
}

static int sif_proc_init(struct tran_fp_data *tran_fp_dev)
{
	tran_fp_dev->pde = NULL;
	return 0;
}

static int sif_proc_deinit(struct tran_fp_data *tran_fp_dev)
{
	if (tran_fp_dev->pde) {
		remove_proc_entry("fp_id", NULL);
		tran_fp_dev->pde = NULL;
	}
	return 0;
}

static int cf_fb_notifier_callback(struct notifier_block *self,
	unsigned long event, void *data)
{
	struct tran_fp_data *dev = g_tran_fp_datap;
	struct fb_event *evdata = data;
	int blank;

	if (event != FB_EVENT_BLANK || !evdata || !evdata->data)
		return 0;
	blank = *(int *)evdata->data;
	if (blank == FB_BLANK_POWERDOWN) {
		dev->fb_status = 0;
	} else if (blank == FB_BLANK_UNBLANK) {
		dev->fb_status = 1;
		if (dev->enable_report_blankon) {
			dev->event_type = 2;
			wake_up(&dev->wq_irq_return);
		}
	}
	return 0;
}

static int sif_fb_notifier_callback(struct notifier_block *self,
	unsigned long event, void *data)
{
	struct fb_event *evdata = data;
	int blank;

	if (event != FB_EVENT_BLANK || !evdata || !evdata->data)
		return 0;
	blank = *(int *)evdata->data;
	if (blank == FB_BLANK_POWERDOWN) {
		g_tran_fp_datap->fb_status = 1;
		tran_netlink_send(g_tran_fp_datap, TRAN_NETLINK_SCREEN_OFF);
	} else if (blank == FB_BLANK_UNBLANK) {
		g_tran_fp_datap->fb_status = 0;
		tran_netlink_send(g_tran_fp_datap, TRAN_NETLINK_SCREEN_ON);
	}
	return 0;
}

static void silfp_work_func(struct work_struct *work)
{
	tran_netlink_send(g_tran_fp_datap, TRAN_NETLINK_IRQ);
}

static irqreturn_t __maybe_unused silfp_irq_handler(int irq, void *handle)
{
	struct tran_fp_data *dev = handle;

	if (!dev->irq_count) {
		pm_wakeup_ws_event(dev->tran_wakelock, 2500, 0);
		queue_work(dev->wqueue, &dev->work_queue);
		complete(&dev->silfp_completion);
	}
	return IRQ_HANDLED;
}

static int fpsensordevinfo_proc_open(struct inode *inode, struct file *file)
{
	return 0;
}

static const struct file_operations fpsensor_proc_fops = {
	.owner = THIS_MODULE,
	.open = fpsensordevinfo_proc_open,
};

static int cf_proc_init(struct tran_fp_data *tran_fp_dev)
{
	tran_fp_dev->pde = proc_create("fpsensor", 0, NULL, &fpsensor_proc_fops);
	return tran_fp_dev->pde ? 0 : -ENOMEM;
}

static int silfp_proc_show(struct seq_file *m, void *v)
{
	seq_puts(m, "\n");
	return 0;
}

static int silfp_proc_open(struct inode *inode, struct file *file)
{
	return single_open(file, silfp_proc_show, NULL);
}

static const struct file_operations silfp_proc_fops = {
	.owner = THIS_MODULE,
	.open = silfp_proc_open,
	.read = seq_read,
	.release = single_release,
};

static int __maybe_unused silfp_proc_create_node(struct tran_fp_data *tran_fp_dev)
{
	if (!tran_fp_dev->pde)
		tran_fp_dev->pde = proc_create("fp_id", 0666, NULL,
			&silfp_proc_fops);
	return tran_fp_dev->pde ? 0 : -ENOMEM;
}

int tran_get_fp_sensor_chip_id(struct tran_fp_data *tran_fp_dev)
{
	u64 id0 = 0, id1 = 0;
	u32 sid = 0;
	int ret;

	ret = cf_spi_transfer(&id0, &id1);
	if (!ret) {
		u8 chip = id0 & 0xff;
		u8 sub = (id0 >> 8) & 0xff;

		if (chip == 0x12 && (sub == 0x12 || sub == 0x31))
			return -ENODEV;
		if (sub >= 0x71 && sub <= 0x73) {
			tran_fp_dev->irq_init = cf_fp_irq_init;
			tran_fp_dev->proc_init = cf_proc_init;
			tran_fp_dev->proc_deinit = cf_proc_deinit;
			strlcpy(tran_fp_dev->ic_name, "fpsensor",
				sizeof(tran_fp_dev->ic_name));
			strlcpy(tran_fp_dev->vendor_name, "chipone_tee",
				sizeof(tran_fp_dev->vendor_name));
			tran_fp_dev->inter_delay = 1000;
			tran_fp_dev->post_delay = 2000;
			tran_fp_dev->notifier.notifier_call = cf_fb_notifier_callback;
			return 0;
		}
	}
	ret = sif_spi_transfer(&sid);
	if (ret)
		return ret;
	if (((sid >> 24) == 'a') || ((sid >> 24) == 'r')) {
		tran_fp_dev->irq_init = sif_fp_irq_init;
		tran_fp_dev->proc_init = sif_proc_init;
		tran_fp_dev->proc_deinit = sif_proc_deinit;
		strlcpy(tran_fp_dev->ic_name, "silead_fp",
			sizeof(tran_fp_dev->ic_name));
		strlcpy(tran_fp_dev->vendor_name, "silead_tee",
			sizeof(tran_fp_dev->vendor_name));
		tran_fp_dev->inter_delay = 3000;
		tran_fp_dev->post_delay = 5000;
		tran_fp_dev->silfp_wakelock_hal = wakeup_source_register(NULL,
			"silfp_wakelock_hal");
		init_completion(&tran_fp_dev->silfp_completion);
		INIT_WORK(&tran_fp_dev->work_queue, silfp_work_func);
		init_waitqueue_head(&tran_fp_dev->silfp_wait);
		tran_fp_dev->notifier.notifier_call = sif_fb_notifier_callback;
		return 0;
	}
	return -ENODEV;
}
