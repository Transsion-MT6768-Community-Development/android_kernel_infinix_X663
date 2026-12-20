/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Symbols stubs needed for GKI compliance
 */

#include "sched.h"

#ifdef CONFIG_MTK_SCHED_EXTENSION
#include "extension/eas_plus.h"
int sched_isolate_cpu(int cpu)
{
	return _sched_isolate_cpu(cpu);
}
EXPORT_SYMBOL_GPL(sched_isolate_cpu);

int sched_unisolate_cpu_unlocked(int cpu)
{
	return __sched_deisolate_cpu_unlocked(cpu);
}
EXPORT_SYMBOL_GPL(sched_unisolate_cpu_unlocked);

int sched_unisolate_cpu(int cpu)
{
	return _sched_deisolate_cpu(cpu);
}
EXPORT_SYMBOL_GPL(sched_unisolate_cpu);
#else
int sched_isolate_cpu(int cpu)
{
	return -EINVAL;
}
EXPORT_SYMBOL_GPL(sched_isolate_cpu);

int sched_unisolate_cpu_unlocked(int cpu)
{
	return -EINVAL;
}
EXPORT_SYMBOL_GPL(sched_unisolate_cpu_unlocked);

int sched_unisolate_cpu(int cpu)
{
	return -EINVAL;
}
EXPORT_SYMBOL_GPL(sched_unisolate_cpu);
#endif

int set_task_boost(int boost, u64 period)
{
	return -EINVAL;
}
EXPORT_SYMBOL_GPL(set_task_boost);
