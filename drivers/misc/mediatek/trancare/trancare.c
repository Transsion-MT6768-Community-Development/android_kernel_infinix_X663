// SPDX-License-Identifier: GPL-2.0
#include <linux/init.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/mutex.h>
#include <linux/string.h>
#include <linux/export.h>
#include <linux/notifier.h>
#include <mt-plat/tranlog.h>

struct tranlog_operations g_tranlog_operation;
EXPORT_SYMBOL(g_tranlog_operation);

struct cloudengine_operations g_cloudengine_operation;
EXPORT_SYMBOL(g_cloudengine_operation);

static struct mutex g_mutex;
static int load_ko_state;

void notify_load_ko(int value)
{
	load_ko_state = value;
}
EXPORT_SYMBOL(notify_load_ko);

int get_load_ko_state(void)
{
	return load_ko_state;
}
EXPORT_SYMBOL(get_load_ko_state);

ssize_t tranlog_local(const char *name, const char *fmt, ...)
{
	char buf[1024];
	va_list args;
	ssize_t (*local)(const char *name, const char *buf, size_t len);

	if (!g_tranlog_operation.local)
		return -1;

	va_start(args, fmt);
	mutex_lock(&g_mutex);
	memset(buf, 0, sizeof(buf));
	vsnprintf(buf, sizeof(buf) - 1, fmt, args);
	mutex_unlock(&g_mutex);
	va_end(args);

	local = g_tranlog_operation.local;
	return local(name, buf, strlen(buf));
}
EXPORT_SYMBOL(tranlog_local);

void tranlog_local_log_nodel(const char *name, const char *fmt, ...)
{
	char buf[1024];
	va_list args;
	void (*local_log_nodel)(const char *name, const char *buf, size_t len);

	if (!g_tranlog_operation.local_log_nodel)
		return;

	va_start(args, fmt);
	mutex_lock(&g_mutex);
	memset(buf, 0, sizeof(buf));
	vsnprintf(buf, sizeof(buf) - 1, fmt, args);
	mutex_unlock(&g_mutex);
	va_end(args);

	local_log_nodel = g_tranlog_operation.local_log_nodel;
	local_log_nodel(name, buf, strlen(buf));
}
EXPORT_SYMBOL(tranlog_local_log_nodel);

void tranlog_setnv_s32(const char *key, int value, int index)
{
	void (*setnv)(const char *key, int value, int index);

	setnv = g_tranlog_operation.setnv_s32;
	if (setnv)
		setnv(key, value, index);
}
EXPORT_SYMBOL(tranlog_setnv_s32);

void tranlog_setnv_s64(const char *key, long long value, int index)
{
	void (*setnv)(const char *key, long long value, int index);

	setnv = g_tranlog_operation.setnv_s64;
	if (setnv)
		setnv(key, value, index);
}
EXPORT_SYMBOL(tranlog_setnv_s64);

void tranlog_setnv_string(const char *key, const char *fmt, ...)
{
	char buf[1024];
	va_list args;
	void (*setnv)(const char *key, const char *buf, size_t len);

	if (!g_tranlog_operation.setnv_string)
		return;

	va_start(args, fmt);
	mutex_lock(&g_mutex);
	memset(buf, 0, sizeof(buf));
	vsnprintf(buf, sizeof(buf) - 1, fmt, args);
	mutex_unlock(&g_mutex);
	va_end(args);

	setnv = g_tranlog_operation.setnv_string;
	setnv(key, buf, strlen(buf));
}
EXPORT_SYMBOL(tranlog_setnv_string);

int tranlog_getnv_s32(const char *key, int default_value)
{
	int (*getnv)(const char *key, int default_value);

	getnv = g_tranlog_operation.getnv_s32;
	if (!getnv)
		return -1;
	return getnv(key, default_value);
}
EXPORT_SYMBOL(tranlog_getnv_s32);

long long tranlog_getnv_s64(const char *key, long long default_value)
{
	long long (*getnv)(const char *key, long long default_value);

	getnv = g_tranlog_operation.getnv_s64;
	if (!getnv)
		return -1;
	return getnv(key, default_value);
}
EXPORT_SYMBOL(tranlog_getnv_s64);

void *alloc_msg(void)
{
	void *(*alloc)(void);

	alloc = g_tranlog_operation.alloc_msg;
	if (!alloc)
		return NULL;
	return alloc();
}
EXPORT_SYMBOL(alloc_msg);

void free_msg(void *msg)
{
	void (*release)(void *msg);

	release = g_tranlog_operation.free_msg;
	if (release)
		release(msg);
}
EXPORT_SYMBOL(free_msg);

void submit_msg(void *msg, int type, unsigned long long value,
		const char *name)
{
	void (*submit)(void *msg, int type, unsigned long long value,
		       const char *name);

	submit = g_tranlog_operation.submit_msg;
	if (submit)
		submit(msg, type, value, name);
}
EXPORT_SYMBOL(submit_msg);

void msg_put_string(void *msg, const char *key, const char *value)
{
	void (*put)(void *msg, const char *key, const char *value);

	put = g_tranlog_operation.msg_put_string;
	if (put)
		put(msg, key, value);
}
EXPORT_SYMBOL(msg_put_string);

void msg_put_int(void *msg, const char *key, int value)
{
	void (*put)(void *msg, const char *key, int value);

	put = g_tranlog_operation.msg_put_int;
	if (put)
		put(msg, key, value);
}
EXPORT_SYMBOL(msg_put_int);

void msg_put_long(void *msg, const char *key, long value)
{
	void (*put)(void *msg, const char *key, long value);

	put = g_tranlog_operation.msg_put_long;
	if (put)
		put(msg, key, value);
}
EXPORT_SYMBOL(msg_put_long);

void msg_put_ll(void *msg, const char *key, long long value)
{
	void (*put)(void *msg, const char *key, long long value);

	put = g_tranlog_operation.msg_put_ll;
	if (put)
		put(msg, key, value);
}
EXPORT_SYMBOL(msg_put_ll);

int is_tid_enable(unsigned long long tid)
{
	int (*enable)(unsigned long long tid);

	enable = g_tranlog_operation.is_tid_enable;
	if (!enable)
		return 0;
	return enable(tid);
}
EXPORT_SYMBOL(is_tid_enable);

int register_athena_notifier(void *nb)
{
	int (*register_nb)(void *nb);

	register_nb = g_tranlog_operation.register_athena_notifier;
	if (!register_nb)
		return -1;
	return register_nb(nb);
}
EXPORT_SYMBOL(register_athena_notifier);

int unregister_athena_notifier(void *nb)
{
	int (*unregister_nb)(void *nb);

	unregister_nb = g_tranlog_operation.unregister_athena_notifier;
	if (!unregister_nb)
		return -1;
	return unregister_nb(nb);
}
EXPORT_SYMBOL(unregister_athena_notifier);

ssize_t tranlog_dump(const char *name, const char *fmt, ...)
{
	char buf[300];
	va_list args;
	ssize_t (*dump)(const char *name, const char *buf, size_t len);

	if (!g_tranlog_operation.dump)
		return -1;

	va_start(args, fmt);
	mutex_lock(&g_mutex);
	memset(buf, 0, sizeof(buf));
	vsnprintf(buf, sizeof(buf) - 1, fmt, args);
	mutex_unlock(&g_mutex);
	va_end(args);

	dump = g_tranlog_operation.dump;
	return dump(name, buf, strlen(buf));
}
EXPORT_SYMBOL(tranlog_dump);

ssize_t tranlog_dump_trigger(void)
{
	ssize_t (*trigger)(void);

	trigger = g_tranlog_operation.dump_trigger;
	if (!trigger)
		return -1;
	return trigger();
}
EXPORT_SYMBOL(tranlog_dump_trigger);

int register_cloudengine_notifier(const char *name, const char *key,
				  struct notifier_block *nb)
{
	int (*register_nb)(const char *name, const char *key,
			   struct notifier_block *nb);

	register_nb = g_cloudengine_operation.register_notifier;
	if (!register_nb)
		return -1;
	return register_nb(name, key, nb);
}
EXPORT_SYMBOL(register_cloudengine_notifier);

int unregister_cloudengine_notifier(const char *name,
				    struct notifier_block *nb)
{
	int (*unregister_nb)(const char *name, struct notifier_block *nb);

	unregister_nb = g_cloudengine_operation.unregister_notifier;
	if (!unregister_nb)
		return -1;
	return unregister_nb(name, nb);
}
EXPORT_SYMBOL(unregister_cloudengine_notifier);

void cloudengine_feed_back(const char *key, int value)
{
	void (*feed_back)(const char *key, int value);

	feed_back = g_cloudengine_operation.feed_back;
	if (feed_back)
		feed_back(key, value);
}
EXPORT_SYMBOL(cloudengine_feed_back);

char *cloudengine_getConfig(const char *key)
{
	char *(*get_config)(const char *key);

	get_config = g_cloudengine_operation.getConfig;
	if (!get_config)
		return NULL;
	return get_config(key);
}
EXPORT_SYMBOL(cloudengine_getConfig);

char *cloudengine_getStringByContent(const char *config, const char *content)
{
	char *(*get_string)(const char *config, const char *content);

	get_string = g_cloudengine_operation.getStringByContent;
	if (!get_string)
		return NULL;
	return get_string(config, content);
}
EXPORT_SYMBOL(cloudengine_getStringByContent);

int cloudengine_getIntByContent(const char *config, const char *content)
{
	int (*get_int)(const char *config, const char *content);

	get_int = g_cloudengine_operation.getIntByContent;
	if (!get_int)
		return -1;
	return get_int(config, content);
}
EXPORT_SYMBOL(cloudengine_getIntByContent);

char *cloudengine_getStringByID(const char *key, const char *content)
{
	char *(*get_string)(const char *key, const char *content);

	get_string = g_cloudengine_operation.getStringByID;
	if (!get_string)
		return NULL;
	return get_string(key, content);
}
EXPORT_SYMBOL(cloudengine_getStringByID);

int cloudengine_getIntByID(const char *key, const char *content)
{
	int (*get_int)(const char *key, const char *content);

	get_int = g_cloudengine_operation.getIntByID;
	if (!get_int)
		return -1;
	return get_int(key, content);
}
EXPORT_SYMBOL(cloudengine_getIntByID);

static int __init trancare_init(void)
{
	mutex_init(&g_mutex);
	if (!load_ko_state) {
		memset(&g_tranlog_operation, 0, sizeof(g_tranlog_operation));
		memset(&g_cloudengine_operation, 0,
		       sizeof(g_cloudengine_operation));
	}
	return 0;
}
module_init(trancare_init);
