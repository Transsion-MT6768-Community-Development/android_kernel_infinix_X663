/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _MT_PLAT_F2FS_TRAN_H
#define _MT_PLAT_F2FS_TRAN_H

#include <linux/types.h>

struct dentry;
struct f2fs_sb_info;
struct file;

struct f2fs_compress_operation {
	int (*is_compress_whitelist)(struct f2fs_sb_info *sbi,
				     struct dentry *dentry);
	int (*update_compress_whitelist)(struct f2fs_sb_info *sbi,
					 const char *name, bool add, bool force);
	bool (*is_enable_compression)(struct f2fs_sb_info *sbi);
	void (*set_compression_option)(struct f2fs_sb_info *sbi);
	ssize_t (*show_compression_list)(struct f2fs_sb_info *sbi, char *buf);
	ssize_t (*set_compression_list)(struct f2fs_sb_info *sbi, char *buf,
					size_t count);
	int (*lz4_decompress_partial)(void *dst, const void *src,
				      size_t dst_len, size_t src_len,
				      bool partial, bool sync);
};

struct app_defrag_operation {
	int (*get_defrag_status)(void);
	void (*set_gc_status)(bool gc_status);
	int (*f2fs_ioctl)(struct file *filp, unsigned int cmd,
			  unsigned long arg);
};

struct fs_defrag_operation {
	int (*get_defrag_state)(void);
	void (*discard_done_handle)(struct f2fs_sb_info *sbi);
	void (*stop_dev_gc)(struct f2fs_sb_info *sbi);
	void (*fs_gc_handle)(struct f2fs_sb_info *sbi);
	void (*trigger)(int value);
	void (*handle)(void);
	void *reserved[3];
};

extern struct f2fs_compress_operation g_f2fs_compress_operation;
extern struct app_defrag_operation g_app_defrag_operation;
extern struct fs_defrag_operation g_fs_defrag_operation;

extern int f2fs_compress_operation_is_compress_whitelist(
					struct f2fs_sb_info *sbi,
					struct dentry *dentry);
extern int f2fs_compress_operation_update_compress_whitelist(
					struct f2fs_sb_info *sbi,
					const char *name, bool add, bool force);
extern bool f2fs_compress_operation_is_enalbe_compression(
					struct f2fs_sb_info *sbi);
extern void f2fs_compress_operation_set_compression_option(
					struct f2fs_sb_info *sbi);
extern ssize_t f2fs_compress_operation_show_compression_list(
					struct f2fs_sb_info *sbi, char *buf);
extern ssize_t f2fs_compress_operation_set_compression_list(
					struct f2fs_sb_info *sbi, char *buf,
					size_t count);
extern int f2fs_compress_operation_lz4_decompress_partial(
					void *dst, const void *src,
					size_t dst_len, size_t src_len,
					bool partial, bool sync);

extern int app_defrag_get_defrag_status(void);
extern void app_defrag_set_gc_status(bool gc_status);
extern int app_defrag_f2fs_ioctl(struct file *filp, unsigned int cmd,
				 unsigned long arg);

extern int fs_defrag_get_defrag_state(void);
extern void fs_defrag_discard_done_handle(struct f2fs_sb_info *sbi);
extern void fs_defrag_stop_dev_gc(struct f2fs_sb_info *sbi);
extern void fs_defrag_fs_gc_handle(struct f2fs_sb_info *sbi);
extern void fs_defrag_trigger(int value);
extern void fs_defrag_handle(void);

#endif /* _MT_PLAT_F2FS_TRAN_H */
