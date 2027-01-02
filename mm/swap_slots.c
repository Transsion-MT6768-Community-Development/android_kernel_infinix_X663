// SPDX-License-Identifier: GPL-2.0
/*
 * Manage cache of swap slots to be used for and returned from
 * swap.
 *
 * Copyright(c) 2016 Intel Corporation.
 *
 * Author: Tim Chen <tim.c.chen@linux.intel.com>
 */

#include <linux/swap_slots.h>
#include <linux/cpu.h>
#include <linux/cpumask.h>
#include <linux/vmalloc.h>
#include <linux/mutex.h>
#include <linux/mm.h>

static DEFINE_PER_CPU(struct swap_slots_cache, swp_slots);
static bool	swap_slot_cache_active;
bool	swap_slot_cache_enabled;
static bool	swap_slot_cache_initialized;
static DEFINE_MUTEX(swap_slots_cache_mutex);
/* Serialize swap slots cache enable/disable operations */
static DEFINE_MUTEX(swap_slots_cache_enable_mutex);

swp_entry_t (*get_swap_page_tran)(struct page *page, bool class);
void (*free_swap_slot_tran)(swp_entry_t entry, bool class);
EXPORT_SYMBOL(get_swap_page_tran);
EXPORT_SYMBOL(free_swap_slot_tran);

bool get_swap_slot_cache_active(void)
{
	return swap_slot_cache_active;
}
EXPORT_SYMBOL(get_swap_slot_cache_active);

bool get_swap_slot_cache_enabled(void)
{
	return swap_slot_cache_enabled;
}
EXPORT_SYMBOL(get_swap_slot_cache_enabled);

bool get_swap_slot_cache_initialized(void)
{
	return swap_slot_cache_initialized;
}
EXPORT_SYMBOL(get_swap_slot_cache_initialized);

bool get_use_swap_slot_cache(void)
{
	return swap_slot_cache_enabled && swap_slot_cache_active &&
		swap_slot_cache_initialized;
}
EXPORT_SYMBOL(get_use_swap_slot_cache);

unsigned long get_swp_slots(void)
{
	return (unsigned long)&swp_slots;
}
EXPORT_SYMBOL(get_swp_slots);

static void drain_slots_cache_cpu(unsigned int cpu, bool free_slots)
{
	struct swap_slots_cache *cache;
	swp_entry_t *slots = NULL;

	cache = &per_cpu(swp_slots, cpu);
	if (cache->slots) {
		mutex_lock(&cache->alloc_lock);
		swapcache_free_entries(cache->slots + cache->cur[0],
				       cache->nr[0]);
		swapcache_free_entries(cache->slots + SWAP_SLOTS_CLASS_SIZE +
				       cache->cur[1], cache->nr[1]);
		cache->cur[0] = 0;
		cache->nr[0] = 0;
		cache->cur[1] = 0;
		cache->nr[1] = 0;
		if (free_slots && cache->slots) {
			kvfree(cache->slots);
			cache->slots = NULL;
		}
		mutex_unlock(&cache->alloc_lock);
	}
	if (cache->slots_ret) {
		spin_lock_irq(&cache->free_lock);
		swapcache_free_entries(cache->slots_ret, cache->n_ret[0]);
		swapcache_free_entries(cache->slots_ret + SWAP_SLOTS_CLASS_SIZE,
				       cache->n_ret[1]);
		cache->n_ret[0] = 0;
		cache->n_ret[1] = 0;
		if (free_slots && cache->slots_ret) {
			slots = cache->slots_ret;
			cache->slots_ret = NULL;
			spin_unlock_irq(&cache->free_lock);
			kvfree(slots);
		} else {
			spin_unlock_irq(&cache->free_lock);
		}
	}
}

bool check_cache_active_tran(void)
{
	long pages;

	if (!swap_slot_cache_enabled || !swap_slot_cache_initialized)
		return false;

	pages = get_nr_swap_pages();
	if (!swap_slot_cache_active) {
		if (pages > num_online_cpus() *
		    THRESHOLD_ACTIVATE_SWAP_SLOTS_CACHE) {
			mutex_lock(&swap_slots_cache_mutex);
			swap_slot_cache_active = true;
			mutex_unlock(&swap_slots_cache_mutex);
		}
		return swap_slot_cache_active;
	}

	/* if global pool of slot caches too low, deactivate cache */
	if (pages < num_online_cpus() *
	    THRESHOLD_DEACTIVATE_SWAP_SLOTS_CACHE) {
		unsigned int cpu;

		mutex_lock(&swap_slots_cache_mutex);
		swap_slot_cache_active = false;
		for_each_online_cpu(cpu)
			drain_slots_cache_cpu(cpu, false);
		mutex_unlock(&swap_slots_cache_mutex);
	}
	return swap_slot_cache_active;
}
EXPORT_SYMBOL(check_cache_active_tran);

void disable_swap_slots_cache_lock(void)
{
	mutex_lock(&swap_slots_cache_enable_mutex);
	swap_slot_cache_enabled = false;
	if (swap_slot_cache_initialized) {
		unsigned int cpu;

		/* serialize with cpu hotplug operations */
		get_online_cpus();
		for_each_online_cpu(cpu)
			drain_slots_cache_cpu(cpu, false);
		put_online_cpus();
	}
}

static void __reenable_swap_slots_cache(void)
{
	swap_slot_cache_enabled = has_usable_swap();
}

void reenable_swap_slots_cache_unlock(void)
{
	__reenable_swap_slots_cache();
	mutex_unlock(&swap_slots_cache_enable_mutex);
}

static int alloc_swap_slot_cache(unsigned int cpu)
{
	struct swap_slots_cache *cache;
	swp_entry_t *slots, *slots_ret;

	slots = kvmalloc(SWAP_SLOTS_CLASS_SIZE * 2 * sizeof(swp_entry_t),
			 GFP_KERNEL | __GFP_ZERO);
	if (!slots)
		return -ENOMEM;

	slots_ret = kvmalloc(SWAP_SLOTS_CLASS_SIZE * 2 * sizeof(swp_entry_t),
			     GFP_KERNEL | __GFP_ZERO);
	if (!slots_ret) {
		kvfree(slots);
		return -ENOMEM;
	}

	mutex_lock(&swap_slots_cache_mutex);
	cache = &per_cpu(swp_slots, cpu);
	if (cache->slots || cache->slots_ret) {
		mutex_unlock(&swap_slots_cache_mutex);
		kvfree(slots);
		kvfree(slots_ret);
		return 0;
	}
	if (!cache->lock_initialized) {
		mutex_init(&cache->alloc_lock);
		spin_lock_init(&cache->free_lock);
		cache->lock_initialized = true;
	}
	cache->nr[0] = 0;
	cache->nr[1] = 0;
	cache->cur[0] = 0;
	cache->cur[1] = 0;
	cache->n_ret[0] = 0;
	cache->n_ret[1] = 0;
	/*
	 * We initialized alloc_lock and free_lock earlier.  We use
	 * !cache->slots or !cache->slots_ret to know if it is safe to acquire
	 * the corresponding lock and use the cache.  Memory barrier below
	 * ensures the assumption.
	 */
	mb();
	cache->slots = slots;
	cache->slots_ret = slots_ret;
	mutex_unlock(&swap_slots_cache_mutex);
	return 0;
}

static int free_slot_cache(unsigned int cpu)
{
	mutex_lock(&swap_slots_cache_mutex);
	drain_slots_cache_cpu(cpu, true);
	mutex_unlock(&swap_slots_cache_mutex);
	return 0;
}

int enable_swap_slots_cache(void)
{
	int ret = 0;

	mutex_lock(&swap_slots_cache_enable_mutex);
	if (swap_slot_cache_initialized) {
		__reenable_swap_slots_cache();
		goto out_unlock;
	}

	ret = cpuhp_setup_state(CPUHP_AP_ONLINE_DYN, "swap_slots_cache",
				alloc_swap_slot_cache, free_slot_cache);
	if (WARN_ONCE(ret < 0, "Cache allocation failed (%s), operating "
			       "without swap slots cache.\n", __func__))
		goto out_unlock;

	swap_slot_cache_initialized = true;
	__reenable_swap_slots_cache();
out_unlock:
	mutex_unlock(&swap_slots_cache_enable_mutex);
	return 0;
}

int free_swap_slot(swp_entry_t entry, bool class)
{
	if (free_swap_slot_tran) {
		free_swap_slot_tran(entry, class & 1);
		return 0;
	}
	swapcache_free_entries(&entry, 1);
	return 0;
}

swp_entry_t get_swap_page(struct page *page, bool class)
{
	swp_entry_t entry;

	entry.val = 0;
	if (get_swap_page_tran) {
		entry = get_swap_page_tran(page, class & 1);
		return entry;
	}

	get_swap_pages(1, &entry, 1, 1);
	if (mem_cgroup_try_charge_swap(page, entry)) {
		put_swap_page(page, entry);
		entry.val = 0;
	}
	return entry;
}
