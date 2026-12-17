// SPDX-License-Identifier: GPL-2.0
/* Stock X663 FT3158 I2C transport. */

#include "focaltech_core.h"
#include <linux/delay.h>
#include <linux/i2c.h>
#include <linux/mutex.h>

static DEFINE_MUTEX(fts_i2c_lock);

int fts_i2c_read(struct i2c_client *client, u8 *writebuf, int writelen,
	u8 *readbuf, int readlen)
{
	struct i2c_msg msgs[2];
	int ret;

	if (!client) {
		FTS_ERROR("fts_i2c_read: client is null");
		return -EINVAL;
	}
	mutex_lock(&fts_i2c_lock);
	if (readlen < 1) {
		ret = 0;
		goto out;
	}
	memset(msgs, 0, sizeof(msgs));
	msgs[0].addr = client->addr;
	if (writelen > 0) {
		msgs[0].flags = 0;
		msgs[0].len = writelen;
		msgs[0].buf = writebuf;
		msgs[1].addr = client->addr;
		msgs[1].flags = I2C_M_RD;
		msgs[1].len = readlen;
		msgs[1].buf = readbuf;
		ret = i2c_transfer(client->adapter, msgs, 2);
	} else {
		msgs[0].flags = I2C_M_RD;
		msgs[0].len = readlen;
		msgs[0].buf = readbuf;
		ret = i2c_transfer(client->adapter, msgs, 1);
	}
	if (ret < 0)
		FTS_ERROR("i2c_transfer(read) failed: %d", ret);
out:
	mutex_unlock(&fts_i2c_lock);
	return ret;
}

int fts_i2c_write(struct i2c_client *client, u8 *writebuf, int writelen)
{
	struct i2c_msg msg;
	int ret;

	if (!client) {
		FTS_ERROR("fts_i2c_write: client is null");
		return -EINVAL;
	}
	mutex_lock(&fts_i2c_lock);
	if (writelen < 1) {
		ret = 0;
		goto out;
	}
	memset(&msg, 0, sizeof(msg));
	msg.addr = client->addr;
	msg.flags = 0;
	msg.len = writelen;
	msg.buf = writebuf;
	ret = i2c_transfer(client->adapter, &msg, 1);
	if (ret < 0)
		FTS_ERROR("i2c_transfer(write) failed: %d", ret);
out:
	mutex_unlock(&fts_i2c_lock);
	return ret;
}

int fts_i2c_write_reg(struct i2c_client *client, u8 addr, u8 value)
{
	u8 buf[2] = { addr, value };

	return fts_i2c_write(client, buf, sizeof(buf));
}

int fts_i2c_read_reg(struct i2c_client *client, u8 addr, u8 *value)
{
	return fts_i2c_read(client, &addr, 1, value, 1);
}

void fts_i2c_hid2std(struct i2c_client *client)
{
	u8 cmd[] = { 0xeb, 0xaa, 0x09 };
	u8 resp[3] = { 0 };
	int ret;

	if (!client) {
		FTS_ERROR("fts_i2c_hid2std: client is null");
		return;
	}
	ret = fts_i2c_write(client, cmd, sizeof(cmd));
	if (ret < 0) {
		FTS_ERROR("HID to standard write failed: %d", ret);
		return;
	}
	msleep(10);
	ret = fts_i2c_read(client, NULL, 0, resp, sizeof(resp));
	if (ret < 0) {
		FTS_ERROR("HID to standard read failed: %d", ret);
		return;
	}
	if (resp[0] != 0xeb || resp[1] != 0xaa || resp[2] != 0x08)
		FTS_ERROR("HID to standard response invalid: %02x %02x %02x",
			resp[0], resp[1], resp[2]);
}

int fts_i2c_init(void)
{
	FTS_FUNC_ENTER();
	FTS_FUNC_EXIT();
	return 0;
}

int fts_i2c_exit(void)
{
	FTS_FUNC_ENTER();
	FTS_FUNC_EXIT();
	return 0;
}
