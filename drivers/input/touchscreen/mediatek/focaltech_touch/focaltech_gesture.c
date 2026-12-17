/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2019 MediaTek Inc.
*/

/*****************************************************************************
 *
 * File Name: focaltech_gestrue.c
 *
 * Author: Focaltech Driver Team
 *
 * Created: 2016-08-08
 *
 * Abstract:
 *
 * Reference:
 *
 *****************************************************************************/

/*****************************************************************************
 * 1.Included header files
 *****************************************************************************/
#include "focaltech_core.h"
#if FTS_GESTURE_EN
/******************************************************************************
 * Private constant and macro definitions using #define
 *****************************************************************************/
#define KEY_GESTURE_U KEY_U
#define KEY_GESTURE_UP KEY_UP
#define KEY_GESTURE_DOWN KEY_DOWN
#define KEY_GESTURE_LEFT KEY_LEFT
#define KEY_GESTURE_RIGHT KEY_RIGHT
#define KEY_GESTURE_O KEY_O
#define KEY_GESTURE_E KEY_E
#define KEY_GESTURE_M KEY_M
#define KEY_GESTURE_L KEY_L
#define KEY_GESTURE_W KEY_W
#define KEY_GESTURE_S KEY_S
#define KEY_GESTURE_V KEY_V
#define KEY_GESTURE_C KEY_C
#define KEY_GESTURE_Z KEY_Z

#define GESTURE_LEFT 0x20
#define GESTURE_RIGHT 0x21
#define GESTURE_UP 0x22
#define GESTURE_DOWN 0x23
#define GESTURE_DOUBLECLICK 0x24
#define GESTURE_O 0x30
#define GESTURE_W 0x31
#define GESTURE_M 0x32
#define GESTURE_E 0x33
#define GESTURE_L 0x44
#define GESTURE_S 0x46
#define GESTURE_V 0x54
#define GESTURE_Z 0x41
#define GESTURE_C 0x34

/*****************************************************************************
 * Private enumerations, structures and unions using typedef
 *****************************************************************************/
/*
 * gesture_id    - mean which gesture is recognised
 * point_num     - points number of this gesture
 * coordinate_x  - All gesture point x coordinate
 * coordinate_y  - All gesture point y coordinate
 * mode          - gesture enable/disable, need enable by host
 *               - 1:enable gesture function(default)  0:disable
 * active        - gesture work flag,
 *                 always set 1 when suspend, set 0 when resume
 */
struct fts_gesture_st {
	u8 gesture_id;
	u8 point_num;
	u16 coordinate_x[256];
	u16 coordinate_y[256];
	u8 mode;
	u8 active;
};

/*****************************************************************************
 * Static variables
 *****************************************************************************/
static struct fts_gesture_st fts_gesture_data;

/*****************************************************************************
 * Global variable or extern global variabls/functions
 *****************************************************************************/

/*****************************************************************************
 * Static function prototypes
 *****************************************************************************/
static ssize_t fts_gesture_show(struct device *dev,
				struct device_attribute *attr, char *buf)
{
	int count = 0;
	u8 val = 0;
	struct input_dev *input_dev = fts_data->input_dev;

	mutex_lock(&input_dev->mutex);
	fts_read_reg(FTS_REG_GESTURE_EN, &val);
	count = snprintf(buf, PAGE_SIZE, "Gesture Mode:%s\n",
			 fts_gesture_data.mode ? "On" : "Off");
	count += snprintf(buf + count, PAGE_SIZE, "Reg(0xD0)=%d\n", val);
	mutex_unlock(&input_dev->mutex);

	return count;
}

static ssize_t fts_gesture_store(struct device *dev,
				 struct device_attribute *attr, const char *buf,
				 size_t count)
{
	struct input_dev *input_dev = fts_data->input_dev;

	mutex_lock(&input_dev->mutex);
	if (FTS_SYSFS_ECHO_ON(buf)) {
		FTS_DEBUG("enable gesture");
		fts_gesture_data.mode = ENABLE;
	} else if (FTS_SYSFS_ECHO_OFF(buf)) {
		FTS_DEBUG("disable gesture");
		fts_gesture_data.mode = DISABLE;
	}
	mutex_unlock(&input_dev->mutex);

	return count;
}

static ssize_t fts_gesture_buf_show(struct device *dev,
				    struct device_attribute *attr, char *buf)
{
	int count = 0;
	int i = 0;
	struct input_dev *input_dev = fts_data->input_dev;
	struct fts_gesture_st *gesture = &fts_gesture_data;

	mutex_lock(&input_dev->mutex);
	count = snprintf(buf, PAGE_SIZE, "Gesture ID:%d\n",
			 gesture->gesture_id);
	count += snprintf(buf + count, PAGE_SIZE, "Gesture PointNum:%d\n",
			  gesture->point_num);
	count += snprintf(buf + count, PAGE_SIZE, "Gesture Points Buffer:\n");

	/* save point data,max:6 */
	for (i = 0; i < FTS_GESTURE_POINTS_MAX; i++) {
		count += snprintf(buf + count, PAGE_SIZE, "%3d(%4d,%4d) ", i,
				  gesture->coordinate_x[i],
				  gesture->coordinate_y[i]);
		if ((i + 1) % 4 == 0)
			count += snprintf(buf + count, PAGE_SIZE, "\n");
	}
	count += snprintf(buf + count, PAGE_SIZE, "\n");
	mutex_unlock(&input_dev->mutex);

	return count;
}

static ssize_t fts_gesture_buf_store(struct device *dev,
				     struct device_attribute *attr,
				     const char *buf, size_t count)
{
	return -EPERM;
}

/* sysfs gesture node
 *   read example: cat  fts_gesture_mode       ---read gesture mode
 *   write example:echo 1 > fts_gesture_mode   --- write gesture mode to 1
 *
 */
static DEVICE_ATTR(fts_gesture_mode, 0644, fts_gesture_show,
		   fts_gesture_store);
/*
 *   read example: cat fts_gesture_buf        --- read gesture buf
 */
static DEVICE_ATTR(fts_gesture_buf, 0644, fts_gesture_buf_show,
		   fts_gesture_buf_store);

static struct attribute *fts_gesture_mode_attrs[] = {
	&dev_attr_fts_gesture_mode.attr, &dev_attr_fts_gesture_buf.attr, NULL,
};

static struct attribute_group fts_gesture_group = {
	.attrs = fts_gesture_mode_attrs,
};

int fts_create_gesture_sysfs(struct device *dev)
{
	int ret = 0;

	ret = sysfs_create_group(&dev->kobj, &fts_gesture_group);
	if (ret) {
		FTS_ERROR("gesture sys node create fail");
		sysfs_remove_group(&dev->kobj, &fts_gesture_group);
		return ret;
	}

	return 0;
}

/*****************************************************************************
 * Name: fts_gesture_readdata
 * Brief: Read information about gesture: enable flag/gesture points..., if ges-
 *        true enable, save gesture points' information, and report to OS.
 *    It will be called this function every interrupt when FTS_GESTURE_EN = 1
 *
 *        gesture data length: 1(enable) + 1(reserve) + 2(header) + 6 * 4
 * Input: ts_data - global struct data
 *        data    - gesture data buffer if non-flash, else NULL
 * Output:
 * Return: 0 - read gesture data successfully, the report data is gesture data
 *         1 - tp not in suspend/gesture not enable in TP FW
 *         -Exx - error
 *****************************************************************************/
int fts_gesture_readdata(struct fts_ts_data *ts_data, u8 *data)
{
	struct fts_gesture_st *gesture = &fts_gesture_data;
	u8 buf[1024] = { 0 };
	u8 addr = FTS_REG_GESTURE_OUTPUT_ADDRESS;
	u8 val = 0, id, points;
	int ret, total, offset, remaining, i, index;

	if (!ts_data->suspended)
		return -EINVAL;
	ret = fts_i2c_read_reg(ts_data->client, FTS_REG_GESTURE_EN, &val);
	if (ret < 0 || val != 1)
		return -EIO;
	memset(gesture, 0, sizeof(*gesture));
	ret = fts_i2c_read(ts_data->client, &addr, 1, buf, 8);
	if (ret < 0)
		return ret;
	id = buf[0];
	points = buf[1];
	total = points * 4 + 2;
	if (total <= 255) {
		ret = fts_i2c_read(ts_data->client, &addr, 1, buf, total);
	} else {
		ret = fts_i2c_read(ts_data->client, &addr, 1, buf, 255);
		offset = 255;
		remaining = total - 255;
		while (ret >= 0 && remaining > 255) {
			ret = fts_i2c_read(ts_data->client, NULL, 0,
				buf + offset, 255);
			offset += 255;
			remaining -= 255;
		}
		if (ret >= 0)
			ret = fts_i2c_read(ts_data->client, NULL, 0,
				buf + offset, remaining);
	}
	if (ret < 0)
		return ret;
	fts_i2c_read_reg(ts_data->client, 0x20, &val);
	ret = GestureIdTranslate(id);
	if (ret < 0)
		return ret;
	gesture->gesture_id = id;
	gesture->point_num = points;
	for (i = 0; i < points; i++) {
		index = i * 4 + 2;
		gesture->coordinate_x[i] = ((buf[index] & 0x0f) << 8) |
			buf[index + 1];
		gesture->coordinate_y[i] = ((buf[index + 2] & 0x0f) << 8) |
			buf[index + 3];
	}
	return 0;
}

void fts_gesture_recovery(struct fts_ts_data *ts_data)
{
	if ((fts_gesture_data.mode == ENABLE) &&
	    (fts_gesture_data.active == ENABLE)) {
		FTS_DEBUG("gesture recovery...");
		fts_write_reg(0xD1, 0xFF);
		fts_write_reg(0xD2, 0xFF);
		fts_write_reg(0xD5, 0xFF);
		fts_write_reg(0xD6, 0xFF);
		fts_write_reg(0xD7, 0xFF);
		fts_write_reg(0xD8, 0xFF);
		fts_write_reg(FTS_REG_GESTURE_EN, ENABLE);
	}
}

int fts_fod_suspend(struct i2c_client *client)
{
	u8 state = 0;
	int i, ret;

	for (i = 0; i < 5; i++) {
		fts_i2c_write_reg(client, 0xd0, 1);
		msleep(1);
		fts_i2c_read_reg(client, 0xd0, &state);
		if (state == 1)
			break;
	}
	if (i == 5)
		FTS_ERROR("failed to enter FOD mode");
	ret = irq_set_irq_wake(client->irq, 1);
	if (ret)
		FTS_ERROR("failed to enable IRQ wake: %d", ret);
	return 0;
}

int fts_gesture_suspend(struct fts_ts_data *ts_data)
{
	u8 state = 0;
	int i, ret;

	if (!fts_doze_status)
		return -EINVAL;
	for (i = 0; i < 5; i++) {
		fts_i2c_write_reg(ts_data->client, 0xd1, 0xff);
		fts_i2c_write_reg(ts_data->client, 0xd2, 0xff);
		fts_i2c_write_reg(ts_data->client, 0xd5, 0xff);
		fts_i2c_write_reg(ts_data->client, 0xd6, 0xff);
		fts_i2c_write_reg(ts_data->client, 0xd7, 0xff);
		fts_i2c_write_reg(ts_data->client, 0xd8, 0xff);
		fts_i2c_write_reg(ts_data->client, 0xd0, 1);
		msleep(1);
		fts_i2c_read_reg(ts_data->client, 0xd0, &state);
		if (state == 1) {
			ret = irq_set_irq_wake(ts_data->irq, 1);
			if (ret)
				FTS_ERROR("failed to enable IRQ wake: %d", ret);
			return 0;
		}
	}
	fts_doze_status = false;
	return -EIO;
}

int fts_gesture_resume(struct fts_ts_data *ts_data)
{
	u8 state = 0;
	int i, ret;

	if (!fts_doze_status)
		return -EINVAL;
	for (i = 0; i < 5; i++) {
		fts_i2c_write_reg(ts_data->client, 0xd0, 0);
		msleep(1);
		fts_i2c_read_reg(ts_data->client, 0xd0, &state);
		if (state == 0)
			break;
	}
	if (i == 5) {
		fts_doze_status = true;
		return -EIO;
	}
	ret = irq_set_irq_wake(ts_data->irq, 0);
	if (ret)
		FTS_ERROR("failed to disable IRQ wake: %d", ret);
	return 0;
}

int fts_gesture_init(struct fts_ts_data *ts_data)
{
	struct input_dev *input_dev = ts_data->input_dev;
	static const unsigned int keys[] = {
		0xc3, 0xbe, 0xb7, 0xb8, 0x74, 0x16, 0x67, 0x6c,
		0x69, 0x6a, 0x18, 0x12, 0x32, 0x26, 0x11, 0x1f,
		0x2f, 0x2c, 0x2e,
	};
	int i, ret;

	for (i = 0; i < ARRAY_SIZE(keys); i++)
		input_set_capability(input_dev, EV_KEY, keys[i]);
	input_dev->keybit[0] |= 0x4d04081460000;
	input_dev->keybit[1] |= 0x168000000000;
	ret = fts_create_gesture_sysfs(ts_data->dev);
	fts_doze_status = true;
	return ret;
}

int fts_gesture_exit(struct fts_ts_data *ts_data)
{
	FTS_FUNC_ENTER();
	sysfs_remove_group(&ts_data->dev->kobj, &fts_gesture_group);
	FTS_FUNC_EXIT();
	return 0;
}
#endif
