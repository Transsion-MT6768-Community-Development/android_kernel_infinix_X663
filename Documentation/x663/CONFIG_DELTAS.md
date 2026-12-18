# Stock-to-current X663 configuration audit

Regenerated on 2026-12-18 from `extracted/config/stock_defconfig.extracted`,
`selene_kernel/arch/arm64/configs/x663_defconfig`, the actual
`out/x663-clean/.config`, and current Kconfig definitions. This replaces the
old baseline-only delta list. Full machine-readable evidence is in
`logs/x663-current-config-differences.json` and `.tsv`; source references are in
`logs/x663-current-config-references.log`.

## Current totals

| Result | Count | Meaning |
| --- | ---: | --- |
| Requested symbols absent from candidate Kconfig | 214 | Includes 112 stock-`n` entries and 103 non-`n` entries |
| Non-`n` absent symbols | 102 | Fully classified below; no empty aliases were added |
| Defined symbols missing from resolved config | 7 | Five stock-`n` cases plus `LZ4HC_COMPRESS` and `SCHED_TUNE` |
| Different resolved values | 2 | `JUMP_LABEL` and IncFS-required `CRYPTO_ZSTD`; both retain stock-required functionality |
| Candidate-added or recomputed symbols | 86 | Expected Kconfig/version dependencies; full data is in the logs |

A symbol in `x663_defconfig` is not proof that code exists or that the final
`.config` enables it. Conversely, an absent Kconfig symbol is not proof that a
feature is missing when the ported implementation is active unconditionally.

## 1. Ported behavior; no alias required (16)

These values have no candidate `CONFIG_*` consumer, but their relevant behavior
is already implemented by the X663 source path. Defining empty Kconfig symbols
would change only config text, not the image.

| Symbols | Active implementation/evidence |
| --- | --- |
| `CUSTOM_TRAN_KERNEL_MAIN_IMGSENSOR`, `MAIN2`, `MAIN3`, `MAIN4`, `SUB`, `SUB2` | Exact camera routing and empty optional slots are encoded by the verified sensor lists, drivers and Makefiles |
| `MTK_FLASHLIGHT_SWITCH_CHANNEL`, `TRAN_FLASHLIGHT_COMPT_DRIVER` | AW36515/OCP81375 channel and compatibility behavior is integrated by their native driver symbols |
| `PROP_TA_CLASS`, `RFC_TA` | Charger class, proprietary TA and RFC detection paths are built by the charger port |
| `TRAN_CHARGER_DIR`, `TRAN_CHARGER_EXTERN_JEITA`, `TRAN_CHARGER_FUNCS_ADD` | Transsion charger helpers and full external JEITA are linked unconditionally |
| `TRAN_LCM_POWER_GPIO`, `TRAN_LCM_SHUTDOWN_ENABLE` | Recovered LCM power and shutdown callbacks are linked unconditionally |
| `TRAN_SECOND_PA` | DT-controlled `dual_speaker_gpio` support is implemented by the MT6768 Transsion audio path |

`TRAN_BATTERY_AGING` has since moved out of this absent-symbol section: it now
has a real Kconfig definition, driver, gauge caller and charger-state consumer,
and resolves to `y`. It is not counted as another no-alias entry.

The 16 underlying symbol names, including the exact string-valued camera
records, are retained in `x663_defconfig` as firmware evidence:

```text
CONFIG_CUSTOM_TRAN_KERNEL_MAIN2_IMGSENSOR
CONFIG_CUSTOM_TRAN_KERNEL_MAIN3_IMGSENSOR
CONFIG_CUSTOM_TRAN_KERNEL_MAIN4_IMGSENSOR
CONFIG_CUSTOM_TRAN_KERNEL_MAIN_IMGSENSOR
CONFIG_CUSTOM_TRAN_KERNEL_SUB2_IMGSENSOR
CONFIG_CUSTOM_TRAN_KERNEL_SUB_IMGSENSOR
CONFIG_MTK_FLASHLIGHT_SWITCH_CHANNEL
CONFIG_PROP_TA_CLASS
CONFIG_RFC_TA
CONFIG_TRAN_CHARGER_DIR
CONFIG_TRAN_CHARGER_EXTERN_JEITA
CONFIG_TRAN_CHARGER_FUNCS_ADD
CONFIG_TRAN_FLASHLIGHT_COMPT_DRIVER
CONFIG_TRAN_LCM_POWER_GPIO
CONFIG_TRAN_LCM_SHUTDOWN_ENABLE
CONFIG_TRAN_SECOND_PA
```

## 2. Metadata-only values (4)

These strings identify the project, PCBA, platform and camera material list but
have no candidate source consumer. Preserve them as firmware metadata; defining
new Kconfig entries would have no image or ABI effect.

```text
CONFIG_CUSTOM_TRAN_CAM_MATERIAL_CODE
CONFIG_CUSTOM_TRAN_PCBA
CONFIG_CUSTOM_TRAN_PROJECT
CONFIG_TRAN_CHIP_PLAT
```

## 3. Native equivalent (1)

- Stock `CONFIG_DEFAULT_SECURITY="selinux"` is represented by current
  `CONFIG_DEFAULT_SECURITY_SELINUX=y`. No compatibility string symbol is needed.

## 4. Guarded consumers requiring provider/platform audit (10)

These symbols do have source references. Adding a definition without its
provider would either be ineffective or cause compile/link failures.

| Symbol | Current evidence and required action |
| --- | --- |
| `MMPROFILE` | 129 references and display/Makefile consumers exist, but `drivers/misc/mediatek/mmp` contains headers only; recover the MMProfile provider and Kconfig before enabling |
| `MTK_AEE_AED`, `MTK_AEE_FEATURE`, `MTK_AEE_IPANIC` | Hundreds of guarded consumers and `aee.h` exist, but the AED/AEE/IPANIC implementation and Kconfig provider are absent |
| `MTK_FPSGO_V3` | GED/FPSGO guards exist; identify the stock FPSGO provider/version before selecting it |
| `MTK_JEITA_STANDARD_SUPPORT` | Generic battery-common guards exist; the X663 switch-charger uses the separately ported Transsion JEITA, so do not enable a second policy blindly |
| `MTK_LM_MODE` | `mtk_lpae.h` has a guard; enabling changes memory-layout assumptions and requires stock memory-map evidence |
| `MTK_PERF_OBSERVER` | APUSYS/performance guards exist; check whether an X663-built consumer and provider exist before defining it |
| `MTK_SELINUX_AEE_WARNING` | Located in MT6357 throttling code, not evidence of an active MT6768 path; verify the built consumer before adding it |
| `MTPROF` | TEE 400 and USB meta guards exist; X663 uses TEE 500, so audit the actual built consumers and profiling provider |

## 5. No candidate consumer (71)

For these symbols, an empty Kconfig alias would be a no-op. They remain audit
leads, not enabled features. A source or stock-binary implementation must be
identified before each is marked ported.

### Memory, filesystem and block (18)

```text
CONFIG_ARCH_SUPPORTS_SPECULATIVE_PAGE_FAULT
CONFIG_DEFRAG_GC
CONFIG_EXFAT_DEFAULT_CODEPAGE
CONFIG_EXFAT_DISCARD
CONFIG_EXFAT_DONT_MOUNT_VFAT
CONFIG_F2FS_FS_EP01
CONFIG_F2FS_FS_LZ4HC
CONFIG_F2FS_TRAN_GC
CONFIG_MMC_BLOCK_IO_LOG
CONFIG_MMC_FFU
CONFIG_MMSTAT_TRACER
CONFIG_PROCESS_RECLAIM
CONFIG_REVERSE_BUDDY
CONFIG_SDCARD_FS
CONFIG_SPECULATIVE_PAGE_FAULT
CONFIG_TRAN_F2FS_DEFRAGMENT
CONFIG_TRAN_MEMORY_FUSION2_SUPPORT
CONFIG_ZRAMINFO_CATCH_STATUS
```

### Platform, diagnostics and performance (24)

```text
CONFIG_ARK
CONFIG_MTK_AEE_HANGDET
CONFIG_MTK_BLOCK_TAG
CONFIG_MTK_CPU_CTRL_CFP
CONFIG_MTK_HANG_DETECT
CONFIG_MTK_HANG_DETECT_DB
CONFIG_MTK_ICE_DEBUG
CONFIG_MTK_IDLE_BALANCE_ENHANCEMENT
CONFIG_MTK_LOAD_TRACKER
CONFIG_MTK_MMPROFILE_SUPPORT
CONFIG_MTK_MM_DEBUG
CONFIG_MTK_PERF_COMMON
CONFIG_MTK_PERF_TRACKER
CONFIG_MTK_PID_MAP
CONFIG_MTK_RESYM
CONFIG_MTK_SCHED_BIG_TASK_MIGRATE
CONFIG_MTK_SCHED_CPU_PREFER
CONFIG_MTK_SCHED_TRACERS
CONFIG_MTK_SYSTRACKER_V2
CONFIG_MTK_TASK_TURBO
CONFIG_PANIC_FLUSH_ENABLE
CONFIG_PRINTK_MTK
CONFIG_PRINTK_MTK_UART_CONSOLE
CONFIG_PRINTK_PREFIX_ENHANCE
```

### Transsion frameworks and optional behavior (28)

```text
CONFIG_TRAN_AFTER_SALE_TOOL
CONFIG_TRAN_ANDROID_BINDER_BLOCK_MONITOR
CONFIG_TRAN_ANDROID_BINDER_BUFFER_EXHAUST_MONITOR
CONFIG_TRAN_ANDROID_BINDER_DEFER_WORK_BLOCK
CONFIG_TRAN_ANDROID_BINDER_SF_PROXY_MONITOR
CONFIG_TRAN_CAMERA_FAKE_STEREO_MAIN3
CONFIG_TRAN_CHARGER_AGING_SUPPORT
CONFIG_TRAN_CHARGER_OTG_LPO_SUPPORT
CONFIG_TRAN_CHARGER_SW_OTG_SUPPORT
CONFIG_TRAN_CHG_TYPE_DETECT_RETRY
CONFIG_TRAN_CUSTOM_LPR
CONFIG_TRAN_DOUBLE_KEY_TRIGGER
CONFIG_TRAN_EXTENSION_WHITELIST_SUPPORT
CONFIG_TRAN_FRE
CONFIG_TRAN_IOMANAGER_SUPPORT
CONFIG_TRAN_MODEM_DUMP
CONFIG_TRAN_OOM_KILLER_OPT
CONFIG_TRAN_OPEN_HEADSET_MIC_TEST
CONFIG_TRAN_PERFLOG
CONFIG_TRAN_PNPMGR
CONFIG_TRAN_PNP_FPSGO_BOOST
CONFIG_TRAN_PNP_GAME_CTL
CONFIG_TRAN_RHI
CONFIG_TRAN_RM_SOLUTION
CONFIG_TRAN_SD_TRAY_SUPPORTED
CONFIG_TRAN_SPDK_SUPPORT
CONFIG_TRAN_TNEK_SUPPORT
CONFIG_TRAN_TRANLOG
```

### Battery identification (1)

```text
CONFIG_MTK_GET_BATTERY_ID_BY_AUXADC
```

Stock symbols already establish some implementation leads, including
`tran_iomanager_init`, `tnek_init`, `tran_battery_driver_init` and
`tran_aging_driver_init`. Their absence from the candidate image means these
frameworks must not be represented as completed merely by retaining defconfig
strings.

## 6. Defined but not emitted (7)

| Symbol | Stock value | Classification |
| --- | --- | --- |
| `CUSTOM_BATTERY_EXTERNAL_CHANNEL` | `n` | Dependency-filtered; no requested runtime change |
| `DEVMPU_MT6779`, `DEVMPU_MT6781` | `n` | Non-target platforms; no requested runtime change |
| `FORTIFY_SOURCE` | `n` | Dependency-filtered; no requested runtime change |
| `MFD_TI_AM335X_TSCADC` | `n` | Non-target hardware; no requested runtime change |
| `LZ4HC_COMPRESS` | `y` | Hidden provider symbol; its stock F2FS/consumer path is absent, so recover the consumer rather than forcing the library symbol |
| `SCHED_TUNE` | `y` | Blocked by active `UCLAMP_TASK`; switching schedtune/UClamp is a scheduler and vendor-ABI decision, not an alias |

## 7. Remaining stock-`n`, candidate-`y` exceptions (2)

The original audit had 34 entries in this class. Parent-selector cleanup now
resolves 32 of them without disabling any stock non-`n` feature. The resolved
set includes `BT`, `BLK_CGROUP`, `EROFS_FS`, `INPUT_FF_MEMLESS`, the listed
HID force-feedback drivers, network options and unused crypto implementations.
`logs/x663-config-drift-resolved.log` records all 70 before/after values and
confirms zero stock non-`n` regressions.

Two exceptions remain because this newer source has dependencies that differ
from the stock implementation:

- `CONFIG_CRYPTO_ZSTD=y`: candidate `INCREMENTAL_FS=y` selects Zstd support,
  while stock IncFS does not. Disabling it requires the matching stock IncFS
  implementation, not an invalid Kconfig override.
- `CONFIG_JUMP_LABEL=y`: candidate `ARM64_USE_LSE_ATOMICS` depends on jump
  labels. Disabling it removed stock-required `ARM64_LSE_ATOMICS=y`, so the
  dependency is retained to preserve atomic instruction behavior and ABI.

Four related candidate-only selectors (`PLAYSTATION_FF`, `CFQ_GROUP_IOSCHED`
and the two EROFS per-CPU thread options) were also removed to prevent unmet
dependencies. `PLAYSTATION_FF=n` is explicit in `x663_defconfig`; the optional
HID driver itself remains enabled. The final Kconfig regeneration has no new
warnings beyond the pre-existing `MTK_CACHE_PARITY_CHECK` dependency warning.

## Audit rules and next actions

1. Do not add empty Kconfig definitions to make the stock/candidate diff look
   smaller. Require a built consumer or an explicitly documented metadata use.
2. For guarded frameworks, recover the provider and dependencies first, then
   compile and compare stock symbols before enabling the option.
3. For no-consumer Transsion features, use stock kallsyms/Ghidra evidence to
   identify the implementation and vendor ABI before porting it.
4. Keep the two remaining dependency exceptions under review, and handle
   `SCHED_TUNE`/UClamp separately with full-build and module-ABI comparisons.
5. This is a source/configuration audit only; it does not claim runtime support
   for any unimplemented framework.
