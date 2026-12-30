# X663 vendor-module ABI report

Generated from the fresh stock modules and the clean `x663_defconfig` build.

- Stock vermagic: `4.19.191-g20c2dd72f5fd-dirty SMP preempt mod_unload modversions aarch64`.
- Candidate vermagic observed in the current `out/x663-net` build (2026-12-30
  FRE batch): `4.19.325-cip133-st17-g72b9b7c4bb3f-dirty SMP preempt mod_unload modversions aarch64`.
- `CONFIG_MODVERSIONS=y` in both configurations. Vermagic differs before symbol CRCs are considered.

## Module inventory

- Stock: 19 modules; candidate: 12 modules; common names: 7.
- Missing candidate modules: `app_defrag.ko`, `f2fs_compress_ko.ko`, `fpsgo.ko`, `memfusion.ko`, `met.ko`, `mm_defrag_ko.ko`, `resmonitor.ko`, `trace_mmstat.ko`, `tran_fre.ko`, `tran_gc_ko.ko`, `trancare.ko`, `udc_lib.ko`.
- Additional candidate modules: `kheaders.ko`, `mt6357-accdet.ko`, `mt6359-accdet.ko`, `tcp_htcp.ko`, `tcp_westwood.ko`.

## Stock symbol CRC comparison

| Module | Required | Exact CRC | Different CRC | Missing export |
| --- | ---: | ---: | ---: | ---: |
| `bt_drv_connac1x.ko` | 104 | 69 | 35 | 0 |
| `connfem.ko` | 50 | 15 | 35 | 0 |
| `fmradio_drv_mt6631.ko` | 99 | 63 | 36 | 0 |
| `gps_drv.ko` | 62 | 43 | 19 | 0 |
| `wlan_drv_gen4m.ko` | 303 | 164 | 139 | 0 |
| `wmt_chrdev_wifi.ko` | 47 | 33 | 14 | 0 |
| `wmt_drv.ko` | 246 | 142 | 104 | 0 |
| **Total** | **911** | **529** | **382** | **0** |

A matching CRC is necessary but does not prove behavioral or vendor ABI compatibility. Any missing export or mismatch blocks direct use of that stock module even if vermagic were forced to match.

The 2026-12-26 FPSGO potential/PnP recovery milestone rebuilt `out/x663-net`
and re-ran the same comparison (`logs/x663-fpsgo-potential-module-abi.log`).
The totals below are unchanged (911 required, 529 exact, 382 different,
0 missing exports), and `Image.gz` SHA-256 is
`ddf3e0f9a5b1e884294aece4578cf2e38b3e4911239ad144476f5356a2c76fe4`.

### `bt_drv_connac1x.ko`

- Different CRC: `__class_create`, `__trace_bprintk`, `__warn_printk`, `_copy_from_iter`, `arm64_const_caps_ready`, `bpf_trace_run4`, `cdev_add`, `cdev_del`, `cdev_init`, `class_destroy`, `cpu_hwcap_keys`, `device_create`, `device_destroy`, `event_triggers_call`, `module_layout`, `of_find_compatible_node`, `of_property_read_variable_u32_array`, `param_ops_uint`, `perf_trace_run_bpf_submit`, `pm_wakeup_ws_event`, `printk`, `proc_create`, `proc_remove`, `snprintf`, `trace_define_field`, `trace_event_buffer_commit`, `trace_event_buffer_reserve`, `trace_event_ignore_this_pid`, `trace_event_raw_init`, `trace_event_reg`, `trace_raw_output_prep`, `trace_seq_printf`, `vsnprintf`, `wakeup_source_register`, `wakeup_source_unregister`.

### `connfem.ko`

- Different CRC: `__class_create`, `__platform_driver_register`, `cdev_add`, `cdev_del`, `cdev_init`, `class_destroy`, `device_create`, `device_destroy`, `devm_iio_channel_get`, `devm_pinctrl_get`, `devm_pinctrl_put`, `gpio_to_desc`, `gpiod_get_raw_value`, `iio_read_channel_processed`, `module_layout`, `of_count_phandle_with_args`, `of_device_get_match_data`, `of_find_property`, `of_get_child_by_name`, `of_get_named_gpio_flags`, `of_get_next_child`, `of_get_property`, `of_parse_phandle`, `of_prop_next_string`, `of_property_count_elems_of_size`, `of_property_match_string`, `of_property_read_string_helper`, `of_property_read_u32_index`, `of_property_read_variable_u32_array`, `param_ops_uint`, `pinctrl_lookup_state`, `pinctrl_select_state`, `platform_driver_unregister`, `printk`, `snprintf`.

### `fmradio_drv_mt6631.ko`

- Different CRC: `__class_create`, `__platform_driver_register`, `__pm_relax`, `__pm_stay_awake`, `cdev_add`, `cdev_del`, `cdev_init`, `class_destroy`, `device_create`, `device_destroy`, `gpio_to_desc`, `gpiod_direction_output_raw`, `gpiod_set_raw_value`, `irq_of_parse_and_map`, `kmalloc_caches`, `kmem_cache_alloc_trace`, `kthread_create_on_node`, `module_layout`, `of_find_compatible_node`, `of_get_named_gpio_flags`, `of_get_property`, `of_property_read_variable_u32_array`, `platform_device_add`, `platform_device_alloc`, `platform_device_put`, `platform_device_unregister`, `platform_driver_unregister`, `printk`, `proc_create`, `release_firmware`, `remove_proc_entry`, `request_firmware`, `sprintf`, `wake_up_process`, `wakeup_source_register`, `wakeup_source_unregister`.

### `gps_drv.ko`

- Different CRC: `__class_create`, `__pm_relax`, `__pm_stay_awake`, `arm64_const_caps_ready`, `cdev_add`, `cdev_del`, `cdev_init`, `class_destroy`, `cpu_hwcap_keys`, `device_create`, `device_destroy`, `kmalloc_caches`, `kmem_cache_alloc_trace`, `module_layout`, `of_property_read_variable_u32_array`, `param_ops_uint`, `printk`, `wakeup_source_register`, `wakeup_source_unregister`.

### `wlan_drv_gen4m.ko`

- Different CRC: `__cfg80211_alloc_event_skb`, `__cfg80211_alloc_reply_skb`, `__cfg80211_send_event_skb`, `__dev_kfree_skb_any`, `__netdev_alloc_skb`, `__platform_driver_register`, `__pm_relax`, `__pm_stay_awake`, `__trace_bprintk`, `__warn_printk`, `alloc_netdev_mqs`, `arm64_const_caps_ready`, `bpf_trace_run1`, `cfg80211_ch_switch_notify`, `cfg80211_classify8021d`, `cfg80211_connect_done`, `cfg80211_del_sta_sinfo`, `cfg80211_disconnected`, `cfg80211_external_auth_request`, `cfg80211_ft_event`, `cfg80211_get_bss`, `cfg80211_inform_bss_data`, `cfg80211_inform_bss_frame_data`, `cfg80211_mgmt_tx_status`, `cfg80211_michael_mic_failure`, `cfg80211_new_sta`, `cfg80211_pmksa_candidate_notify`, `cfg80211_put_bss`, `cfg80211_ready_on_channel`, `cfg80211_remain_on_channel_expired`, `cfg80211_roamed`, `cfg80211_rx_mgmt`, `cfg80211_scan_done`, `cfg80211_sched_scan_results`, `cfg80211_sched_scan_stopped`, `cfg80211_tdls_oper_request`, `cfg80211_unlink_bss`, `cfg80211_vendor_cmd_reply`, `connectivity_export_show_stack`, `consume_skb`, `cpu_hwcap_keys`, `device_init_wakeup`, `dma_alloc_from_dev_coherent`, `dma_release_from_dev_coherent`, `dummy_dma_ops`, `eth_type_trans`, `ether_setup`, `event_triggers_call`, `free_netdev`, `ieee80211_get_channel`, `init_net`, `irq_of_parse_and_map`, `kfree_skb`, `kmalloc_caches`, `kmem_cache_alloc_trace`, `kobject_uevent`, `kobject_uevent_env`, `kthread_create_on_node`, `misc_deregister`, `misc_register`, `module_layout`, `napi_gro_flush`, `napi_gro_receive`, `netif_carrier_off`, `netif_carrier_on`, `netif_device_attach`, `netif_device_detach`, `netif_napi_add`, `netif_rx`, `netif_rx_ni`, `netif_tx_stop_all_queues`, `netif_tx_wake_queue`, `nla_put`, `nla_put_nohdr`, `of_address_to_resource`, `of_find_compatible_node`, `of_iomap`, `of_parse_phandle`, `of_property_read_string`, `of_property_read_variable_u32_array`, `of_property_read_variable_u64_array`, `of_reserved_mem_device_init_by_idx`, `perf_trace_run_bpf_submit`, `platform_driver_unregister`, `pm_wakeup_ws_event`, `printk`, `proc_create`, `proc_mkdir`, `proc_set_user`, `register_netdev`, `register_netdevice`, `register_set_p2p_mode_handler`, `regulatory_hint`, `release_firmware`, `remove_proc_entry`, `remove_proc_subtree`, `request_firmware`, `rps_needed`, `scnprintf`, `seq_lseek`, `seq_open`, `seq_printf`, `seq_puts`, `seq_read`, `seq_release`, `set_user_nice`, `skb_copy_expand`, `skb_dequeue`, `skb_pull_rcsum`, `skb_push`, `skb_put`, `skb_queue_head`, `skb_queue_tail`, `skb_realloc_headroom`, `skb_trim`, `snprintf`, `sprintf`, `sscanf`, `trace_define_field`, `trace_event_buffer_commit`, `trace_event_buffer_reserve`, `trace_event_ignore_this_pid`, `trace_event_raw_init`, `trace_event_reg`, `trace_raw_output_prep`, `trace_seq_printf`, `unregister_netdev`, `unregister_netdevice_queue`, `vsnprintf`, `vsprintf`, `wake_up_process`, `wakeup_source_register`, `wakeup_source_unregister`, `wiphy_apply_custom_regulatory`, `wiphy_free`, `wiphy_new_nm`, `wiphy_register`, `wiphy_unregister`, `wireless_send_event`.

### `wmt_chrdev_wifi.ko`

- Different CRC: `__class_create`, `cdev_add`, `cdev_del`, `cdev_init`, `class_destroy`, `dev_get_by_name`, `device_create`, `device_destroy`, `init_net`, `kmalloc_caches`, `kmem_cache_alloc_trace`, `module_layout`, `param_ops_uint`, `printk`.

### `wmt_drv.ko`

- Different CRC: `__alloc_skb`, `__class_create`, `__netlink_kernel_create`, `__nlmsg_put`, `__platform_driver_register`, `__pm_relax`, `__pm_runtime_disable`, `__pm_stay_awake`, `__trace_bprintk`, `alarm_cancel`, `alarm_init`, `alarm_start_relative`, `arm64_const_caps_ready`, `cdev_add`, `cdev_del`, `cdev_init`, `class_destroy`, `connectivity_export_mmc_io_rw_direct`, `connectivity_export_show_stack`, `cpu_hwcap_keys`, `crc32_le`, `device_create`, `device_destroy`, `devm_clk_get`, `devm_pinctrl_get`, `devm_pinctrl_put`, `devm_thermal_zone_of_sensor_register`, `genl_register_family`, `genl_unregister_family`, `genlmsg_put`, `gpio_to_desc`, `gpiod_direction_output_raw`, `gpiod_get_raw_value`, `gpiod_to_irq`, `init_net`, `irq_get_irq_data`, `irq_of_parse_and_map`, `kfree_skb`, `kmalloc_caches`, `kmem_cache_alloc_trace`, `kthread_create_on_node`, `kthread_stop`, `module_layout`, `mtk_btif_exp_rx_thread_get`, `n_tty_ioctl_helper`, `netlink_kernel_release`, `netlink_unicast`, `nla_put`, `of_find_compatible_node`, `of_find_device_by_node`, `of_get_child_by_name`, `of_get_named_gpio_flags`, `of_iomap`, `of_match_node`, `of_parse_phandle`, `of_property_read_variable_u32_array`, `of_reserved_mem_lookup`, `param_ops_uint`, `pinctrl_lookup_state`, `pinctrl_select_state`, `platform_driver_unregister`, `pm_runtime_enable`, `printk`, `proc_create`, `proc_remove`, `regmap_read`, `regmap_write`, `regulator_disable`, `regulator_enable`, `regulator_get`, `regulator_set_voltage`, `release_firmware`, `remap_pfn_range`, `remove_proc_entry`, `request_firmware`, `sdio_claim_host`, `sdio_claim_irq`, `sdio_disable_func`, `sdio_enable_func`, `sdio_f0_readb`, `sdio_f0_writeb`, `sdio_get_host_pm_caps`, `sdio_readb`, `sdio_readl`, `sdio_readsb`, `sdio_register_driver`, `sdio_release_host`, `sdio_release_irq`, `sdio_set_block_size`, `sdio_set_host_pm_flags`, `sdio_unregister_driver`, `sdio_writeb`, `sdio_writel`, `sdio_writesb`, `set_user_nice`, `snprintf`, `sprintf`, `tty_driver_flush_buffer`, `tty_register_ldisc`, `vsnprintf`, `wake_up_process`, `wakeup_source_register`, `wakeup_source_unregister`, `wmt_export_platform_bridge_register`.

## `tran_fre.ko` FRE/PnP symbol comparison (2026-12-30)

The stock `tran_fre.ko` imports 25 FRE/PnP symbols. All 25 are now exported
from the candidate `vmlinux` with non-GPL `EXPORT_SYMBOL` (required because
the stock module is Proprietary) and are present in `out/x663-net/Module.symvers`
(`logs/x663-fre-abi-verify.log`). The comparison against the stock module
`__versions` CRCs gives 11 exact matches, 14 different CRCs and 0 missing
exports; the seven common stock modules above remain at 911 required / 529
exact / 382 different / 0 missing.

| Symbol | Stock CRC | Candidate CRC | Result |
| --- | ---: | ---: | --- |
| `fpsgo_systrace_mask` | `0d8ac7cf` | `0d8ac7cf` | exact |
| `__fpsgo_systrace_c` | `c76c6ebd` | `c76c6ebd` | exact |
| `fbt_free_bhr` | `58001e75` | `58001e75` | exact |
| `fbt_potential_lock` | `7e2b4eeb` | `7e2b4eeb` | exact |
| `fbt_potential_unlock` | `bc4eaf86` | `bc4eaf86` | exact |
| `fre_idr_preload` | `8f0739d4` | `8f0739d4` | exact |
| `fre_idr_preload_end` | `eb2cc923` | `eb2cc923` | exact |
| `fre_get_time` | `cf7dbf76` | `cf7dbf76` | exact |
| `g_tran_pnp_forecast_resuce_en` | `3b2fb97b` | `3b2fb97b` | exact |
| `g_fre_ml_test_mask` | `0779cc19` | `0779cc19` | exact |
| `g_fre_init_ready` | `702ba87e` | `702ba87e` | exact |
| `fre_work_create` | `500960a0` | `3465089e` | different |
| `fre_work_stop` | `6238bdbe` | `675e2212` | different |
| `fre_irq_work_create` | `387c5234` | `87dd700a` | different |
| `fre_irq_work_queue` | `3963627a` | `8fdbdf05` | different |
| `fre_kthread_queue_work` | `cc435fd3` | `5503bf80` | different |
| `fre_idr_alloc` | `1cf5ae3a` | `7e34400f` | different |
| `fre_idr_remove` | `92fa8430` | `907c9920` | different |
| `fre_idr_find` | `5758fa3b` | `bdf63c4f` | different |
| `fre_put_task_struct` | `484bcf38` | `19902efe` | different |
| `fre_get_task_struct` | `e56b8092` | `2dffeeb2` | different |
| `fre_get_task_struct_by_vpid` | `d7f861ce` | `e9e11f51` | different |
| `fre_get_task_uid` | `5f7a4c41` | `cfc9f0f5` | different |
| `fre_potential_ops` | `c134d68c` | `b5aa2533` | different |
| `fbt_potential_add_freq_ceiling` | `c5105ba0` | `d9b94e78` | different |

Root causes of the 14 different CRCs:

- The twelve `fre_*` task/kthread/irq/idr wrappers hash kernel struct types
  (`struct task_struct`, `struct kthread_worker`, `struct kthread_work`,
  `struct irq_work`, `struct idr`/`radix_tree_root`) that changed between
  stock 4.19.191 and candidate 4.19.325. Candidate `include/linux/radix-tree.h`
  maps `radix_tree_root` to `struct xarray`, `include/linux/irq_work.h` stores
  `flags` as `atomic_t`, and `struct task_struct` (including nested lock state
  and candidate `CONFIG_TASKS_TRACE_RCU=y`, absent from stock) differs from
  the stock headers and configuration.
- `fbt_potential_add_freq_ceiling` uses the stock render-record field offsets
  `+0x40`, `+0x58`, `+0xd8` and `+0x1670`; the candidate `struct render_info`
  is only `0x1580` bytes and has a different vendor header layout, so the
  stock struct-typed declaration cannot be reconstructed from candidate
  headers. The candidate prototype is `void (void *)`.
- `fre_potential_ops` is the stock `0x90`-byte 18-slot table, declared in the
  candidate as `unsigned long long fre_potential_ops[18]`. Probing arrays,
  pointer arrays, function-pointer arrays, typedefs, qualifiers and variadic
  forms did not reproduce the stock genksyms stream, and the stock header is
  absent from repository history.

No fake declarations or symbol overrides are used to force these CRCs.
Separately, the candidate vermagic differs from stock, so direct loading of
the stock module remains blocked even for exact-CRC symbols. The helper
behavior was checked against the stock vmlinux disassembly, and the full
`Image.gz modules` build passes (`logs/x663-fre-build.log`, `Image.gz` SHA-256
`058f8870f40bc0c925c28cbc9d54d90e1852e7ed12804db07bba964aa0972f98`).
