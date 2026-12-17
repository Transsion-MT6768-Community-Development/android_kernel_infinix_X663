// SPDX-License-Identifier: GPL-2.0
/* Stock X663 Transsion gesture, FOD and proc helpers. */

#include "focaltech_core.h"
#include "focaltech_transsion.h"
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/uaccess.h>

static DEFINE_MUTEX(gesture_data_mutex);
static DEFINE_MUTEX(fingerprint_mutex);
static u8 gesture_support[32];
static u8 gesture_last_id = 0xcc;
static u16 gesture_last_state;
static int gesture_status;

static bool gesture_supported(u8 id)
{
	return (gesture_support[id >> 3] >> (id & 7)) & 1;
}

static void gesture_update_status(void)
{
	gesture_status = fts_gesture_extra2 ||
		(fts_gesture_extra1 || fts_doubleclick_enabled);
}

int GestureHandle(void)
{
	struct input_dev *input = fts_data->input_dev;
	u8 id = gesture_last_id;

	if (id == 0xfc) {
		input_event(input, EV_KEY, 0xc3, 1);
		input_event(input, EV_SYN, SYN_REPORT, 0);
		fts_fod_key_pending = true;
		return 0;
	}
	if (fts_fod_key_pending) {
		input_event(input, EV_KEY, 0xc3, 0);
		input_event(input, EV_SYN, SYN_REPORT, 0);
		fts_fod_key_pending = false;
		return 0;
	}
	if (fts_doze_status && gesture_supported(id) &&
	    (id - 0x61 > 25 || fts_gesture_extra1)) {
		gesture_last_state = 0;
		input_event(input, EV_KEY, 0xb7, 1);
		input_event(input, EV_SYN, SYN_REPORT, 0);
		input_event(input, EV_KEY, 0xb7, 0);
		input_event(input, EV_SYN, SYN_REPORT, 0);
		return 0;
	}
	return -EINVAL;
}

int GestureIdTranslate(u32 id)
{
	switch (id) {
	case 0x20:
		gesture_last_id = 0xbb;
		break;
	case 0x21:
		gesture_last_id = 0xaa;
		break;
	case 0x22:
		gesture_last_id = 0xba;
		break;
	case 0x23:
		gesture_last_id = 0xab;
		break;
	case 0x24:
		gesture_last_id = 0xcc;
		break;
	case 0x26:
		gesture_last_id = 0xfc;
		break;
	case 0x30:
		gesture_last_id = 0x6f;
		break;
	case 0x31:
		gesture_last_id = 0x77;
		break;
	case 0x32:
		gesture_last_id = 0x6d;
		break;
	case 0x33:
		gesture_last_id = 0x65;
		break;
	case 0x34:
		gesture_last_id = 0x63;
		break;
	case 0x46:
		gesture_last_id = 0x73;
		break;
	case 0x54:
		gesture_last_id = 0x76;
		break;
	case 0x65:
		gesture_last_id = 0x7a;
		break;
	default:
		gesture_last_id = 0xff;
		break;
	}
	return GestureHandle();
}

static ssize_t gesture_data_read(struct file *file, char __user *buffer,
	size_t count, loff_t *ppos)
{
	char id = gesture_last_id == 0xcc ? 'f' : gesture_last_id;
	char buf[4];
	int len;

	if (*ppos)
		return 0;
	len = scnprintf(buf, sizeof(buf), "%c\n", id);
	if (len > count)
		return -EINVAL;
	if (copy_to_user(buffer, buf, len))
		return -EFAULT;
	*ppos += len;
	return len;
}

static ssize_t gesture_data_write(struct file *file, const char __user *buffer,
	size_t count, loff_t *ppos)
{
	char buf[4] = { '0', '0', '0', '\0' };
	unsigned int code, delta;
	bool enable;

	if (count < 3 || copy_from_user(buf, buffer, 3))
		return -EFAULT;
	mutex_lock(&gesture_data_mutex);
	if (buf[0] == 'f' && buf[1] == 'p') {
		fts_fod_enabled = buf[2] == '1';
		goto out;
	}
	enable = buf[2] == '1';
	if (!enable && buf[2] != '2')
		goto invalid;
	if (buf[1] == 'l') {
		fts_gesture_extra1 = enable;
		gesture_status = enable ? 1 :
			(fts_doubleclick_enabled || fts_gesture_extra2);
		goto out;
	}
	if (!((buf[1] >= 'a' && buf[1] <= 'c') || buf[1] == '0'))
		goto invalid;
	if (buf[0] < 'A' || buf[0] > 'z')
		goto invalid;
	if (buf[1] == '0') {
		code = (u8)buf[0];
	} else {
		buf[2] = '\0';
		code = simple_strtoul(buf, NULL, 16);
	}
	if (code >= 256)
		goto invalid;
	delta = code - 0xaa;
	if (enable) {
		gesture_support[code >> 3] |= BIT(code & 7);
		if (delta < 0x23) {
			if (delta == 0x22)
				fts_doubleclick_enabled = true;
			else if (!(BIT(delta) & 0x30003))
				fts_gesture_extra2 = true;
		}
	} else {
		gesture_support[code >> 3] &= ~BIT(code & 7);
		if (delta < 0x23) {
			if (delta == 0x22)
				fts_doubleclick_enabled = false;
			else if (!(BIT(delta) & 0x30003))
				fts_gesture_extra2 = false;
		}
	}
	gesture_update_status();
out:
	mutex_unlock(&gesture_data_mutex);
	return count;
invalid:
	mutex_unlock(&gesture_data_mutex);
	return -EINVAL;
}

static int gesture_data_open(struct inode *inode, struct file *file)
{
	return 0;
}

static const struct file_operations gesture_function_fops = {
	.owner = THIS_MODULE,
	.open = gesture_data_open,
	.read = gesture_data_read,
	.write = gesture_data_write,
	.llseek = noop_llseek,
};

static ssize_t gesture_status_read(struct file *file, char __user *buffer,
	size_t count, loff_t *ppos)
{
	char buf[256];
	int len;

	if (*ppos)
		return 0;
	len = scnprintf(buf, sizeof(buf),
		"w:%d;\no:%d;\nm:%d;\ne:%d;\nc:%d;\nz:%d;\ns:%d;\nv:%d;\n^:%d;\n>:%d;\nall:%d;\ncc:%d;\n",
		gesture_supported(0x77), gesture_supported(0x6f),
		gesture_supported(0x6d), gesture_supported(0x65),
		gesture_supported(0x63), gesture_supported(0x7a),
		gesture_supported(0x73), gesture_supported(0x76),
		gesture_supported(0x5e), gesture_supported(0x3e),
		fts_gesture_extra1, (gesture_last_state >> 12) & 1);
	if (len > count)
		return -EINVAL;
	if (copy_to_user(buffer, buf, len))
		return -EFAULT;
	*ppos += len;
	return len;
}

static ssize_t gesture_status_write(struct file *file,
	const char __user *buffer, size_t count, loff_t *ppos)
{
	return 0;
}

static int gesture_status_open(struct inode *inode, struct file *file)
{
	return 0;
}

static const struct file_operations gesture_state_fops = {
	.owner = THIS_MODULE,
	.open = gesture_status_open,
	.read = gesture_status_read,
	.write = gesture_status_write,
	.llseek = noop_llseek,
};

int gesture_init_node(void)
{
	mutex_init(&gesture_data_mutex);
	gesture_last_id = 0xcc;
	gesture_last_state = 0;
	memset(gesture_support, 0, sizeof(gesture_support));
	if (!proc_create("gesture_function", 0666, NULL, &gesture_function_fops))
		return -1;
	if (!proc_create("gesture_state", 0666, NULL, &gesture_state_fops))
		return -1;
	return 0;
}

static ssize_t fingerprint_status_write(struct file *file,
	const char __user *buffer, size_t count, loff_t *ppos)
{
	char mode;

	if (copy_from_user(&mode, buffer, 1))
		return -EFAULT;
	mutex_lock(&fingerprint_mutex);
	switch (mode) {
	case '0':
		fts_i2c_write_reg(fts_data->client, 0x8e, 0);
		fts_fingerprint_status = 0;
		break;
	case '1':
		fts_i2c_write_reg(fts_data->client, 0x8e, 0);
		fts_fingerprint_status = 1;
		break;
	case '2':
		fts_i2c_write_reg(fts_data->client, 0x8e, 1);
		fts_fingerprint_status = 2;
		break;
	default:
		mutex_unlock(&fingerprint_mutex);
		return count;
	}
	mutex_unlock(&fingerprint_mutex);
	return count;
}

static int fingerprint_status_show(struct seq_file *m, void *v)
{
	return 0;
}

static int fingerprint_status_open(struct inode *inode, struct file *file)
{
	return single_open(file, fingerprint_status_show, NULL);
}

static const struct file_operations fingerprint_status_fops = {
	.owner = THIS_MODULE,
	.open = fingerprint_status_open,
	.read = seq_read,
	.write = fingerprint_status_write,
	.llseek = seq_lseek,
	.release = single_release,
};

int fingerprint_status_init(void)
{
	return proc_create("fingerprint_status", 0666, NULL,
		&fingerprint_status_fops) ? 0 : -1;
}
