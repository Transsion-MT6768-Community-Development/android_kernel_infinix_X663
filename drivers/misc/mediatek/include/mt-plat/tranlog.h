/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _MT_PLAT_TRANLOG_H
#define _MT_PLAT_TRANLOG_H

#include <linux/types.h>

struct notifier_block;

struct tranlog_operations {
	ssize_t (*local)(const char *name, const char *buf, size_t len);
	void (*local_log_nodel)(const char *name, const char *buf, size_t len);
	void (*setnv_s32)(const char *key, int value, int index);
	void (*setnv_s64)(const char *key, long long value, int index);
	void (*setnv_string)(const char *key, const char *buf, size_t len);
	int (*getnv_s32)(const char *key, int default_value);
	long long (*getnv_s64)(const char *key, long long default_value);
	void *(*alloc_msg)(void);
	void (*free_msg)(void *msg);
	void (*submit_msg)(void *msg, int type, unsigned long long value,
			   const char *name);
	void (*msg_put_string)(void *msg, const char *key, const char *value);
	void (*msg_put_int)(void *msg, const char *key, int value);
	void (*msg_put_long)(void *msg, const char *key, long value);
	void (*msg_put_ll)(void *msg, const char *key, long long value);
	int (*is_tid_enable)(unsigned long long tid);
	int (*register_athena_notifier)(void *nb);
	int (*unregister_athena_notifier)(void *nb);
	ssize_t (*dump)(const char *name, const char *buf, size_t len);
	ssize_t (*dump_trigger)(void);
};

struct cloudengine_operations {
	int (*register_notifier)(const char *name, const char *key,
				 struct notifier_block *nb);
	int (*unregister_notifier)(const char *name,
				   struct notifier_block *nb);
	void (*feed_back)(const char *key, int value);
	char *(*getConfig)(const char *key);
	char *(*getStringByContent)(const char *config, const char *content);
	int (*getIntByContent)(const char *config, const char *content);
	char *(*getStringByID)(const char *key, const char *content);
	int (*getIntByID)(const char *key, const char *content);
};

extern struct tranlog_operations g_tranlog_operation;
extern struct cloudengine_operations g_cloudengine_operation;

extern void notify_load_ko(int value);
extern int get_load_ko_state(void);
extern ssize_t tranlog_local(const char *name, const char *fmt, ...);
extern void tranlog_local_log_nodel(const char *name, const char *fmt, ...);
extern void tranlog_setnv_s32(const char *key, int value, int index);
extern void tranlog_setnv_s64(const char *key, long long value, int index);
extern void tranlog_setnv_string(const char *key, const char *fmt, ...);
extern int tranlog_getnv_s32(const char *key, int default_value);
extern long long tranlog_getnv_s64(const char *key, long long default_value);
extern void *alloc_msg(void);
extern void free_msg(void *msg);
extern void submit_msg(void *msg, int type, unsigned long long value,
		       const char *name);
extern void msg_put_string(void *msg, const char *key, const char *value);
extern void msg_put_int(void *msg, const char *key, int value);
extern void msg_put_long(void *msg, const char *key, long value);
extern void msg_put_ll(void *msg, const char *key, long long value);
extern int is_tid_enable(unsigned long long tid);
extern int register_athena_notifier(void *nb);
extern int unregister_athena_notifier(void *nb);
extern ssize_t tranlog_dump(const char *name, const char *fmt, ...);
extern ssize_t tranlog_dump_trigger(void);

extern int register_cloudengine_notifier(const char *name, const char *key,
					 struct notifier_block *nb);
extern int unregister_cloudengine_notifier(const char *name,
					   struct notifier_block *nb);
extern void cloudengine_feed_back(const char *key, int value);
extern char *cloudengine_getConfig(const char *key);
extern char *cloudengine_getStringByContent(const char *config,
					    const char *content);
extern int cloudengine_getIntByContent(const char *config,
				       const char *content);
extern char *cloudengine_getStringByID(const char *key,
				       const char *content);
extern int cloudengine_getIntByID(const char *key, const char *content);

#endif /* _MT_PLAT_TRANLOG_H */
