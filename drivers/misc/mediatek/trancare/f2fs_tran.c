// SPDX-License-Identifier: GPL-2.0
#include <linux/export.h>
#include <linux/fs.h>
#include <linux/types.h>
#include <mt-plat/f2fs_tran.h>

struct f2fs_compress_operation g_f2fs_compress_operation;
EXPORT_SYMBOL(g_f2fs_compress_operation);

struct app_defrag_operation g_app_defrag_operation;
EXPORT_SYMBOL(g_app_defrag_operation);

struct fs_defrag_operation g_fs_defrag_operation;
EXPORT_SYMBOL(g_fs_defrag_operation);

int f2fs_compress_operation_is_compress_whitelist(struct f2fs_sb_info *sbi,
						  struct dentry *dentry)
{
	if (g_f2fs_compress_operation.is_compress_whitelist)
		return g_f2fs_compress_operation.is_compress_whitelist(sbi,
								      dentry);
	return 0;
}
EXPORT_SYMBOL(f2fs_compress_operation_is_compress_whitelist);

int f2fs_compress_operation_update_compress_whitelist(
					struct f2fs_sb_info *sbi,
					const char *name, bool add, bool force)
{
	if (g_f2fs_compress_operation.update_compress_whitelist)
		return g_f2fs_compress_operation.update_compress_whitelist(sbi,
								name, add, force);
	return 0;
}
EXPORT_SYMBOL(f2fs_compress_operation_update_compress_whitelist);

bool f2fs_compress_operation_is_enalbe_compression(struct f2fs_sb_info *sbi)
{
	if (g_f2fs_compress_operation.is_enable_compression)
		return g_f2fs_compress_operation.is_enable_compression(sbi);
	return false;
}
EXPORT_SYMBOL(f2fs_compress_operation_is_enalbe_compression);

void f2fs_compress_operation_set_compression_option(struct f2fs_sb_info *sbi)
{
	if (g_f2fs_compress_operation.set_compression_option)
		g_f2fs_compress_operation.set_compression_option(sbi);
}
EXPORT_SYMBOL(f2fs_compress_operation_set_compression_option);

ssize_t f2fs_compress_operation_show_compression_list(
					struct f2fs_sb_info *sbi, char *buf)
{
	if (g_f2fs_compress_operation.show_compression_list)
		return g_f2fs_compress_operation.show_compression_list(sbi, buf);
	return 0;
}
EXPORT_SYMBOL(f2fs_compress_operation_show_compression_list);

ssize_t f2fs_compress_operation_set_compression_list(
					struct f2fs_sb_info *sbi, char *buf,
					size_t count)
{
	if (g_f2fs_compress_operation.set_compression_list)
		return g_f2fs_compress_operation.set_compression_list(sbi, buf,
								       count);
	return 0;
}
EXPORT_SYMBOL(f2fs_compress_operation_set_compression_list);

int f2fs_compress_operation_lz4_decompress_partial(
					void *dst, const void *src,
					size_t dst_len, size_t src_len,
					bool partial, bool sync)
{
	if (g_f2fs_compress_operation.lz4_decompress_partial)
		return g_f2fs_compress_operation.lz4_decompress_partial(dst, src,
							dst_len, src_len,
							partial, sync);
	return 0;
}
EXPORT_SYMBOL(f2fs_compress_operation_lz4_decompress_partial);

int app_defrag_get_defrag_status(void)
{
	if (g_app_defrag_operation.get_defrag_status)
		return g_app_defrag_operation.get_defrag_status();
	return -1;
}
EXPORT_SYMBOL(app_defrag_get_defrag_status);

void app_defrag_set_gc_status(bool gc_status)
{
	if (g_app_defrag_operation.set_gc_status)
		g_app_defrag_operation.set_gc_status(gc_status);
}
EXPORT_SYMBOL(app_defrag_set_gc_status);

int app_defrag_f2fs_ioctl(struct file *filp, unsigned int cmd,
			  unsigned long arg)
{
	if (g_app_defrag_operation.f2fs_ioctl)
		return g_app_defrag_operation.f2fs_ioctl(filp, cmd, arg);
	return -1;
}
EXPORT_SYMBOL(app_defrag_f2fs_ioctl);

int fs_defrag_get_defrag_state(void)
{
	if (g_fs_defrag_operation.get_defrag_state)
		return g_fs_defrag_operation.get_defrag_state();
	return -1;
}

void fs_defrag_discard_done_handle(struct f2fs_sb_info *sbi)
{
	if (g_fs_defrag_operation.discard_done_handle)
		g_fs_defrag_operation.discard_done_handle(sbi);
}

void fs_defrag_stop_dev_gc(struct f2fs_sb_info *sbi)
{
	if (g_fs_defrag_operation.stop_dev_gc)
		g_fs_defrag_operation.stop_dev_gc(sbi);
}

void fs_defrag_fs_gc_handle(struct f2fs_sb_info *sbi)
{
	if (g_fs_defrag_operation.fs_gc_handle)
		g_fs_defrag_operation.fs_gc_handle(sbi);
}

void fs_defrag_trigger(int value)
{
	if (g_fs_defrag_operation.trigger)
		g_fs_defrag_operation.trigger(value);
}

void fs_defrag_handle(void)
{
	if (g_fs_defrag_operation.handle)
		g_fs_defrag_operation.handle();
}
EXPORT_SYMBOL(fs_defrag_handle);
