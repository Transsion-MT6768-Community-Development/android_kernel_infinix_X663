/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (c) 2019 MediaTek Inc.
 */
#ifndef __FBT_CPU_H__
#define __FBT_CPU_H__

#include "fpsgo_base.h"

extern int fpsgo_fbt2xgf_get_dep_list_num(int pid, unsigned long long bufID);
extern int fpsgo_fbt2xgf_get_dep_list(int pid, int count,
		struct fpsgo_loading *arr, unsigned long long bufID);

#if defined(CONFIG_MTK_FPSGO) || defined(CONFIG_MTK_FPSGO_V3)
void fpsgo_ctrl2fbt_dfrc_fps(int fps_limit);
void fpsgo_ctrl2fbt_cpufreq_cb(int cid, unsigned long freq);
void fpsgo_ctrl2fbt_vsync(unsigned long long ts);
void fpsgo_comp2fbt_frame_start(struct render_info *thr,
		unsigned long long ts);
void fpsgo_comp2fbt_deq_end(struct render_info *thr,
		unsigned long long ts);

void fpsgo_base2fbt_node_init(struct render_info *obj);
void fpsgo_base2fbt_item_del(struct fbt_thread_loading *obj,
		struct fbt_thread_blc *pblc,
		struct fpsgo_loading *pdep,
		struct render_info *thr);
int fpsgo_base2fbt_get_max_blc_pid(int *pid, unsigned long long *buffer_id);
void fpsgo_comp2fbt_bypass_enq(void);
void fpsgo_comp2fbt_bypass_disconnect(void);
void fpsgo_base2fbt_set_bypass(int has_bypass);
void fpsgo_base2fbt_check_max_blc(void);
void fpsgo_base2fbt_no_one_render(void);
void fpsgo_base2fbt_only_bypass(void);
void fpsgo_base2fbt_set_min_cap(struct render_info *thr, int min_cap);
void fpsgo_base2fbt_clear_llf_policy(struct render_info *thr,
						int orig_policy);
void fpsgo_base2fbt_cancel_jerk(struct render_info *thr);
int fpsgo_base2fbt_is_finished(struct render_info *thr);
void fpsgo_uboost2fbt_uboost(struct render_info *thr);
void fpsgo_base2fbt_stop_boost(struct render_info *thr);

int __init fbt_cpu_init(void);
void __exit fbt_cpu_exit(void);

int fpsgo_ctrl2fbt_switch_fbt(int enable);
int fbt_switch_ceiling(int value);

/* fbt_cpu_set_* helpers */
int fbt_cpu_set_loading_th(unsigned int th);
int fbt_cpu_set_adjust_loading(unsigned int val);
int fbt_cpu_set_rescue_enhance_f(unsigned int val);
int fbt_cpu_set_deqtime_bound(int val);

/* fbt_potential wrappers */
unsigned long fbt_potential_lock(void);
void fbt_potential_unlock(unsigned long flags);
void fbt_potential_init(void);
int fbt_potential_register_render(void *callback);
int fbt_potential_mark_dep_locked(void *callback);
int fbt_potential_unmark_dep_locked(void *callback);
void fbt_potential_update_task(void *callback, void *arg1, void *arg2, void *arg3);
void fbt_potential_start_frame(void *callback, void *arg1, void *arg2, void *arg3);
void fbt_potential_start_frame_post(void *callback, void *arg1, void *arg2, void *arg3);
void fbt_potential_end_frame(void *callback, void *arg1, void *arg2, void *arg3);
void fbt_potential_end_frame_post(void *callback, void *arg1, void *arg2, void *arg3);
void fbt_potential_post_feedback(void *callback, void *arg1, void *arg2, void *arg3);
void fbt_potential_predict(void *callback, void *arg1, void *arg2, void *arg3);
void fbt_potential_exit_task(void *callback);
int fbt_potential_predict_task(void *callback, void *arg1, void *arg2, void *arg3);
int fbt_potential_get_boost_status(void *callback);
int fbt_potential_set_boost_status(void *callback, int val);
void sched_potential_running_task_tracking(void *callback, void *arg1, void *arg2, void *arg3);
void sched_potential_update_status(void *callback, void *arg1, void *arg2, void *arg3);
void fbt_potential_add_freq_ceiling(void *param);

/* PnP FBT CPU getters/setters */
int pnp_fbt_cpu_get_bhr(char *buf);
int pnp_fbt_cpu_get_bhr_opp(char *buf);
int pnp_fbt_cpu_get_rescue_opp_c(char *buf);
int pnp_fbt_cpu_get_rescue_opp_f(char *buf);
int pnp_fbt_cpu_get_rescue_percent(char *buf);
int pnp_fbt_cpu_get_min_rescue_percent(char *buf);
int pnp_fbt_cpu_get_run_time_percent(char *buf);
int pnp_fbt_cpu_get_short_rescue_ns(char *buf);
int pnp_fbt_cpu_get_short_min_rescue_p(char *buf);
int pnp_fbt_cpu_get_variance(char *buf);
int pnp_fbt_cpu_get_floor_bound(char *buf);
int pnp_fbt_cpu_get_floor_kmin(char *buf);
int pnp_fbt_cpu_get_floor_opp(char *buf);
int pnp_fbt_cpu_get_loading_th(char *buf);
int pnp_fbt_cpu_get_adjust_loading(char *buf);
int pnp_fbt_cpu_get_ultra_rescue(char *buf);
int pnp_fbt_cpu_get_rescue_enhance_f(char *buf);
int pnp_fbt_cpu_get_deqtime_bound(char *buf);
int pnp_fbt_cpu_get_llf_policy(char *buf);
int pnp_fbt_cpu_get_boost_ta(char *buf);
int pnp_fbt_cpu_get_tgt_time_en(char *buf);
int pnp_fbt_cpu_get_tgt_time_offset_a(char *buf);
int pnp_fbt_cpu_get_tgt_time_offset_b(char *buf);
int pnp_fbt_cpu_get_forecast_resuce_en(char *buf);
int pnp_fbt_cpu_get_forecast_resuce_list(void *out);

int pnp_fbt_cpu_set_bhr(const char *buf, size_t count);
int pnp_fbt_cpu_set_bhr_opp(const char *buf, size_t count);
int pnp_fbt_cpu_set_rescue_opp_c(const char *buf, size_t count);
int pnp_fbt_cpu_set_rescue_opp_f(const char *buf, size_t count);
int pnp_fbt_cpu_set_rescue_percent(const char *buf, size_t count);
int pnp_fbt_cpu_set_min_rescue_percent(const char *buf, size_t count);
int pnp_fbt_cpu_set_run_time_percent(const char *buf, size_t count);
int pnp_fbt_cpu_set_short_min_rescue_p(const char *buf, size_t count);
int pnp_fbt_cpu_set_short_rescue_ns(const char *buf, size_t count);
int pnp_fbt_cpu_set_variance(const char *buf, size_t count);
int pnp_fbt_cpu_set_floor_bound(const char *buf, size_t count);
int pnp_fbt_cpu_set_floor_kmin(const char *buf, size_t count);
int pnp_fbt_cpu_set_floor_opp(const char *buf, size_t count);
int pnp_fbt_cpu_set_loading_th(const char *buf, size_t count);
int pnp_fbt_cpu_set_adjust_loading(const char *buf, size_t count);
int pnp_fbt_cpu_set_rescue_enhance_f(const char *buf, size_t count);
int pnp_fbt_cpu_set_deqtime_bound(const char *buf, size_t count);
int pnp_fbt_cpu_set_llf_policy(const char *buf, size_t count);
int pnp_fbt_cpu_set_boost_ta(const char *buf, size_t count);
int pnp_fbt_cpu_set_ultra_rescue(const char *buf, size_t count);
int pnp_fbt_cpu_set_tgt_time_en(const char *buf, size_t count);
int pnp_fbt_cpu_set_tgt_time_offset_a(const char *buf, size_t count);
int pnp_fbt_cpu_set_tgt_time_offset_b(const char *buf, size_t count);
int pnp_fbt_cpu_set_forecast_resuce_en(const char *buf, size_t count);
int pnp_fbt_cpu_set_forecast_resuce_list(const char *buf, size_t count);
int pnp_fbt_cpu_set_boost_mode(const char *buf, size_t count);

/* PnP FRE getters/setters */
int pnp_fre_get_db_cmd(char *buf);
int pnp_fre_set_db_cmd(const char *buf, size_t count);
int pnp_fre_get_db_status(char *buf);
int pnp_fre_set_db_status(const char *buf, size_t count);

#else
static inline void fpsgo_ctrl2fbt_dfrc_fps(int fps_limit) { }
static inline void fpsgo_ctrl2fbt_cpufreq_cb(int cid,
		unsigned long freq) { }
static inline void fpsgo_ctrl2fbt_vsync(unsigned long long ts) { }
static inline void fpsgo_comp2fbt_frame_start(struct render_info *thr,
	unsigned long long ts) { }
static inline void fpsgo_comp2fbt_deq_end(struct render_info *thr,
		unsigned long long ts) { }

static inline int fbt_cpu_init(void) { return 0; }
static inline void fbt_cpu_exit(void) { }

static inline int fpsgo_ctrl2fbt_switch_fbt(int enable) { return 0; }

static inline void fpsgo_base2fbt_node_init(struct render_info *obj) { }
static inline void fpsgo_base2fbt_item_del(
		struct fbt_thread_loading *obj, struct fbt_thread_blc *pblc,
		struct fpsgo_loading *pdep,
		struct render_info *thr) { }
static inline int fpsgo_base2fbt_get_max_blc_pid(int *pid,
		unsigned long long *buffer_id) { return 0; }
static inline void fpsgo_comp2fbt_bypass_enq(void) { }
static inline void fpsgo_comp2fbt_bypass_disconnect(void) { }
static inline void fpsgo_base2fbt_set_bypass(int has_bypass) { }
static inline void fpsgo_base2fbt_check_max_blc(void) { }
static inline void fpsgo_base2fbt_no_one_render(void) { }
static inline void fpsgo_base2fbt_only_bypass(void) { }
static inline int fbt_switch_ceiling(int en) { return 0; }
static inline void fpsgo_base2fbt_set_min_cap(struct render_info *thr,
				int min_cap) { }
static inline void fpsgo_base2fbt_clear_llf_policy(struct render_info *thr,
				int orig_policy) { }
static inline void fpsgo_base2fbt_cancel_jerk(struct render_info *thr) { }
static inline int fpsgo_base2fbt_is_finished(struct render_info *thr) { return 0; }
static inline void fpsgo_uboost2fbt_uboost(struct render_info *thr) { }
static inline void fpsgo_base2fbt_stop_boost(struct render_info *thr) { }

#endif

#endif
