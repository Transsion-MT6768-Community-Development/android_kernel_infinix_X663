/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _LINUX_SWAP_SLOTS_H
#define _LINUX_SWAP_SLOTS_H

#include <linux/swap.h>
#include <linux/spinlock.h>
#include <linux/mutex.h>

#define SWAP_SLOTS_CACHE_SIZE			SWAP_BATCH
#define SWAP_SLOTS_CLASS_SIZE			64
#define SWAP_SLOTS_CLASS_OFFSET			0x200
#define THRESHOLD_ACTIVATE_SWAP_SLOTS_CACHE	(5*SWAP_SLOTS_CACHE_SIZE)
#define THRESHOLD_DEACTIVATE_SWAP_SLOTS_CACHE	(2*SWAP_SLOTS_CACHE_SIZE)

struct swap_slots_cache {
	bool		lock_initialized;
	struct mutex	alloc_lock; /* protects slots, nr, cur */
	swp_entry_t	*slots;
	int		nr[2];
	int		cur[2];
	spinlock_t	free_lock;  /* protects slots_ret, n_ret */
	swp_entry_t	*slots_ret;
	int		n_ret[2];
};

void disable_swap_slots_cache_lock(void);
void reenable_swap_slots_cache_unlock(void);
int enable_swap_slots_cache(void);
int free_swap_slot(swp_entry_t entry, bool class);
swp_entry_t get_swap_page(struct page *page, bool class);

bool get_swap_slot_cache_active(void);
bool get_swap_slot_cache_enabled(void);
bool get_swap_slot_cache_initialized(void);
bool get_use_swap_slot_cache(void);
unsigned long get_swp_slots(void);
bool check_cache_active_tran(void);

extern bool swap_slot_cache_enabled;
extern swp_entry_t (*get_swap_page_tran)(struct page *page, bool class);
extern void (*free_swap_slot_tran)(swp_entry_t entry, bool class);

#endif /* _LINUX_SWAP_SLOTS_H */
