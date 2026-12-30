// SPDX-License-Identifier: GPL-2.0
#include <linux/init.h>
#include <linux/module.h>
#include <linux/fs.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/uaccess.h>
#include <linux/string.h>
#include <linux/stat.h>
#include <linux/export.h>

static struct proc_dir_entry *tran_iomanager_dir;
static char tran_iomanager_activity_buf[128];

static int tran_iomanager_activity_show(struct seq_file *m, void *v)
{
	if (strlen(tran_iomanager_activity_buf) > 2)
		seq_printf(m, "%s", tran_iomanager_activity_buf);
	else
		seq_printf(m, "default\n");
	return 0;
}

static int tran_iomanager_activity_open(struct inode *inode,
					struct file *file)
{
	return single_open(file, tran_iomanager_activity_show,
			   PDE_DATA(inode));
}

static ssize_t tran_iomanager_activity_write(struct file *file,
					     const char __user *ubuf,
					     size_t count, loff_t *ppos)
{
	size_t len;
	int ret;

	if (count == 0)
		return -1;

	len = min_t(size_t, count, sizeof(tran_iomanager_activity_buf));
	memset(tran_iomanager_activity_buf, 0,
	       sizeof(tran_iomanager_activity_buf));
	ret = copy_from_user(tran_iomanager_activity_buf, ubuf, len);
	if (ret < 0)
		return -1;
	return len;
}

static const struct file_operations tran_iomanager_activity_fops = {
	.llseek = seq_lseek,
	.read = seq_read,
	.write = tran_iomanager_activity_write,
	.open = tran_iomanager_activity_open,
	.release = single_release,
};

static void tran_iomanager_init_procfs(void)
{
	struct proc_dir_entry *entry;

	tran_iomanager_dir = proc_mkdir("iomanager", NULL);
	entry = proc_create("activity", S_IFREG | 0444,
			    tran_iomanager_dir,
			    &tran_iomanager_activity_fops);
	if (!entry)
		pr_err("[iomanager} %s: failed to initialize procfs", __func__);
}

static int __init tran_iomanager_init(void)
{
	if (tran_iomanager_dir)
		return 0;
	tran_iomanager_init_procfs();
	return 0;
}
module_init(tran_iomanager_init);
