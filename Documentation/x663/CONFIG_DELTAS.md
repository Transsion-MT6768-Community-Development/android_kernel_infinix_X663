# Stock-to-current X663 configuration audit

Regenerated on 2026-12-21 from `extracted/config/stock_defconfig.extracted`,
`selene_kernel/arch/arm64/configs/x663_defconfig`, the actual
`out/x663-net/.config` (built with Android Clang 11.0.1 and `LLVM=1`), and
current Kconfig definitions. This replaces the old baseline-only delta list.
Full machine-readable evidence is in `logs/x663-current-config-differences.json`
and `.tsv`; source references are in `logs/x663-current-config-references.log`.

## Current totals

| Result | Count | Meaning |
| --- | ---: | --- |
| Requested symbols absent from candidate Kconfig | 177 | Includes 106 stock-`n` entries and 71 non-`n` entries |
| Non-`n` absent symbols | 71 | Fully classified below; no empty aliases were added |
| Defined symbols missing from resolved config | 6 | Five stock-`n` cases plus `LZ4HC_COMPRESS` |
| Different resolved values | 2 | `JUMP_LABEL` and IncFS-required `CRYPTO_ZSTD`; both retain stock-required functionality |
| Candidate-added or recomputed symbols | 86 | Expected Kconfig/version dependencies; full data is in the logs |

A symbol in `x663_defconfig` is not proof that code exists or that the final
`.config` enables it. Conversely, an absent Kconfig symbol is not proof that a
feature is missing when the ported implementation is active unconditionally.

The restored FPSGO/task-turbo/provider batch now resolves the stock scheduler
options with real implementations: `CONFIG_MTK_FPSGO_V3=y`,
`CONFIG_MTK_TASK_TURBO=y`, `CONFIG_SCHED_TUNE=y`, `CONFIG_UCLAMP_TASK=y`,
`CONFIG_UCLAMP_TASK_GROUP=y`, `CONFIG_MTK_SCHED_CPU_PREFER=y`,
`CONFIG_MTK_SCHED_BIG_TASK_MIGRATE=y`, `CONFIG_MTK_SCHED_TRACERS=y`,
`CONFIG_MTK_SCHED_EXTENSION=y`, `CONFIG_MTK_SCHED_INTEROP=y`,
`CONFIG_MTK_SCHED_LB_ENHANCEMENT=y`, `CONFIG_MTK_IDLE_BALANCE_ENHANCEMENT=y`,
`CONFIG_MTK_CPU_CTRL_CFP=y` and `CONFIG_MTK_LOAD_TRACKER=y`. Stock
`CONFIG_MTK_CORE_CTL`, `CONFIG_MTK_GBE` and `CONFIG_MTK_FRS` remain unset.
`SCHED_TUNE` is no longer a missing defined symbol: it now coexists with active
UClamp through the stock two-argument active-update API and root schedtune
sysctl path described in `PORTING_NOTES.md`.

The 2026-12-26 FPSGO potential/PnP recovery batch made no configuration
changes; the counts below remain unchanged from this audit. The 2026-12-30
FRE framework batch adds the real `CONFIG_TRAN_FRE` Kconfig bool (depends on
`MTK_FPSGO_V3 && MACH_MT6768`), resolving the existing `CONFIG_TRAN_FRE=y`
selection in `x663_defconfig`; the resolved config keeps `CONFIG_TRAN_FRE=y`.
The 2026-12-30 tranlog/resource-monitor provider batch adds the real
`CONFIG_TRAN_TRANLOG`, `CONFIG_TRAN_IOMANAGER_SUPPORT` and
`CONFIG_TRAN_RM_SOLUTION` Kconfig bools under `drivers/misc/mediatek/trancare/`,
resolving their existing defconfig selections; the regenerated config differs
from the pre-batch config only by those three symbols becoming `=y`
(`logs/x663-net-config.pre-trancare`). The 2026-12-30 f2fs defrag/compress
provider batch makes no configuration changes: `f2fs_tran.o` is built under the
existing `CONFIG_F2FS_FS=y`, so the resolved config is unchanged. The 2026-12-30
tran_gc provider batch also makes no configuration changes: `tran_gc.o` is
built unconditionally under `drivers/misc/mediatek/trancare/`, and the stock
`CONFIG_F2FS_TRAN_GC` behavior is active without adding an empty alias or
changing the resolved config. The 2026-12-31 reverse-buddy provider
batch adds real Kconfig bools for `CONFIG_REVERSE_BUDDY` (under `mm/Kconfig`)
and `CONFIG_F2FS_TRAN_GC`, `CONFIG_TRAN_F2FS_DEFRAGMENT` and
`CONFIG_DEFRAG_GC` (under `fs/f2fs/Kconfig`) with prompts so the existing
`x663_defconfig` selections resolve to `y` instead of being dropped as unknown
symbols. The regenerated config has `CONFIG_REVERSE_BUDDY=y`,
`CONFIG_F2FS_TRAN_GC=y`, `CONFIG_TRAN_F2FS_DEFRAGMENT=y`,
`CONFIG_DEFRAG_GC=y`, `CONFIG_COMPACTION=y`, `CONFIG_CMA=y`,
`CONFIG_MEMORY_ISOLATION=y` and `CONFIG_F2FS_FS=y`; those four symbols move
out of the no-candidate-consumer list below.

## 1. Ported behavior; no alias required (15)

These values have no candidate `CONFIG_*` consumer, but their relevant behavior
is already implemented by the X663 source path. Defining empty Kconfig symbols
would change only config text, not the image.

| Symbols | Active implementation/evidence |
| --- | --- |
| `CUSTOM_TRAN_KERNEL_MAIN_IMGSENSOR`, `MAIN2`, `MAIN3`, `MAIN4`, `SUB`, `SUB2` | Exact camera routing and empty optional slots are encoded by the verified sensor lists, drivers and Makefiles |
| `MTK_FLASHLIGHT_SWITCH_CHANNEL`, `TRAN_FLASHLIGHT_COMPT_DRIVER` | AW36515/OCP81375 channel and compatibility behavior is integrated by their native driver symbols |
| `PROP_TA_CLASS`, `RFC_TA` | Charger class, proprietary TA and RFC detection paths are built by the charger port |
| `TRAN_CHARGER_EXTERN_JEITA`, `TRAN_CHARGER_FUNCS_ADD` | Transsion charger helpers and full external JEITA are linked unconditionally |
| `TRAN_LCM_POWER_GPIO`, `TRAN_LCM_SHUTDOWN_ENABLE` | Recovered LCM power and shutdown callbacks are linked unconditionally |
| `TRAN_SECOND_PA` | DT-controlled `dual_speaker_gpio` support is implemented by the MT6768 Transsion audio path |

`TRAN_BATTERY_AGING` and `TRAN_CHARGER_DIR` have since moved out of this
absent-symbol section: they now have real Kconfig definitions and consumers and
resolve to `y`. `TRAN_CHARGER_AGING_SUPPORT`, `TRAN_AFTER_SALE_TOOL`,
`MTK_GET_BATTERY_ID_BY_AUXADC` and `TRAN_CHG_TYPE_DETECT_RETRY` likewise moved
out of the no-consumer section. They are not counted as additional no-alias
entries.

The 15 underlying symbol names, including the exact string-valued camera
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

## 4. Guarded consumers requiring provider/platform audit (1)

These symbols do have source references. Adding a definition without its
provider would either be ineffective or cause compile/link failures.
`MTK_AEE_FEATURE`, `MTK_AEE_AED`, `MTK_AEE_IPANIC`, `MTK_CPU_CTRL_CFP`,
`MTK_LOAD_TRACKER`, `MTK_AEE_HANGDET`, `MMPROFILE`, `MTK_SELINUX_AEE_WARNING`,
`MTK_PERF_OBSERVER`, `MTK_RESYM`, `MTPROF`, `MTK_FPSGO_V3`,
`MTK_TASK_TURBO`, `MTK_SCHED_CPU_PREFER`, `MTK_SCHED_BIG_TASK_MIGRATE`,
`MTK_SCHED_TRACERS` and `MTK_IDLE_BALANCE_ENHANCEMENT` have been restored with
real Kconfig definitions, source integration and verified consumers, so they
are no longer listed here.

| Symbol | Current evidence and required action |
| --- | --- |
| `MTK_JEITA_STANDARD_SUPPORT` | Legacy guards exist only in unbuilt gauge-20/legacy charging files; the active gauge-30 charger uses the separately ported Transsion JEITA plus the restored unconditional `sw_jeita_state_machine_init()` path, so no empty alias is added |

## 5. No candidate consumer (41)

For these symbols, an empty Kconfig alias would be a no-op. They remain audit
leads, not enabled features. A source or stock-binary implementation must be
identified before each is marked ported.

### Memory, filesystem and block (13)

```text
CONFIG_ARCH_SUPPORTS_SPECULATIVE_PAGE_FAULT
CONFIG_EXFAT_DEFAULT_CODEPAGE
CONFIG_EXFAT_DISCARD
CONFIG_EXFAT_DONT_MOUNT_VFAT
CONFIG_F2FS_FS_EP01
CONFIG_F2FS_FS_LZ4HC
CONFIG_MMC_FFU
CONFIG_MMSTAT_TRACER
CONFIG_PROCESS_RECLAIM
CONFIG_SDCARD_FS
CONFIG_SPECULATIVE_PAGE_FAULT
CONFIG_TRAN_MEMORY_FUSION2_SUPPORT
CONFIG_ZRAMINFO_CATCH_STATUS
```

### Platform, diagnostics and performance (8)

```text
CONFIG_ARK
CONFIG_MTK_HANG_DETECT
CONFIG_MTK_HANG_DETECT_DB
CONFIG_MTK_ICE_DEBUG
CONFIG_MTK_MM_DEBUG
CONFIG_MTK_PID_MAP
CONFIG_MTK_SYSTRACKER_V2
CONFIG_PANIC_FLUSH_ENABLE
```

### Transsion frameworks and optional behavior (20)

```text
CONFIG_TRAN_ANDROID_BINDER_BLOCK_MONITOR
CONFIG_TRAN_ANDROID_BINDER_BUFFER_EXHAUST_MONITOR
CONFIG_TRAN_ANDROID_BINDER_DEFER_WORK_BLOCK
CONFIG_TRAN_ANDROID_BINDER_SF_PROXY_MONITOR
CONFIG_TRAN_CAMERA_FAKE_STEREO_MAIN3
CONFIG_TRAN_CHARGER_OTG_LPO_SUPPORT
CONFIG_TRAN_CHARGER_SW_OTG_SUPPORT
CONFIG_TRAN_CUSTOM_LPR
CONFIG_TRAN_DOUBLE_KEY_TRIGGER
CONFIG_TRAN_EXTENSION_WHITELIST_SUPPORT
CONFIG_TRAN_MODEM_DUMP
CONFIG_TRAN_OOM_KILLER_OPT
CONFIG_TRAN_OPEN_HEADSET_MIC_TEST
CONFIG_TRAN_PERFLOG
CONFIG_TRAN_PNP_FPSGO_BOOST
CONFIG_TRAN_PNP_GAME_CTL
CONFIG_TRAN_RHI
CONFIG_TRAN_SD_TRAY_SUPPORTED
CONFIG_TRAN_SPDK_SUPPORT
CONFIG_TRAN_TNEK_SUPPORT
```

Stock symbols already establish some implementation leads, including
`tran_iomanager_init`, `tnek_init`, `tran_battery_driver_init` and
`tran_aging_driver_init`. Their absence from the candidate image means these
frameworks must not be represented as completed merely by retaining defconfig
strings. `TRAN_PNPMGR` is now a real Kconfig bool (depends on
`MTK_FPSGO_V3 && MACH_MT6768`) implementing the stock `pnpmgr` driver under
`fpsgo_v3_topology/pnpmgr/`, with `TRAN_PNP_FPSGO_BOOST` and
`TRAN_PNP_GAME_CTL` depending on it; the stock-only `pnp_fbt_cpu_*`,
`fbt_potential_*` and related FPSGO/FBT symbols are implemented and emitted in
the candidate image. The FRE kernel helper layer is now implemented under
`fpsgo_v3_topology/fre/` with real `TRAN_FRE` Kconfig, and exact `tran_fre.ko`
import/export evidence is recorded in `MODULE_ABI_REPORT.md`; the FSTB PnP
interfaces and the documented CRC gaps remain unresolved. The stock
tranlog/cloudengine and resource-monitor providers are implemented under
`drivers/misc/mediatek/trancare/` with real `TRAN_TRANLOG`,
`TRAN_IOMANAGER_SUPPORT` and `TRAN_RM_SOLUTION` Kconfig symbols; the remaining
Transsion entries in this list, including `TRAN_TNEK_SUPPORT` and
`TRAN_PERFLOG`, still have no candidate consumer.

## 6. Defined but not emitted (6)

| Symbol | Stock value | Classification |
| --- | --- | --- |
| `CUSTOM_BATTERY_EXTERNAL_CHANNEL` | `n` | Dependency-filtered; no requested runtime change |
| `DEVMPU_MT6779`, `DEVMPU_MT6781` | `n` | Non-target platforms; no requested runtime change |
| `FORTIFY_SOURCE` | `n` | Dependency-filtered; no requested runtime change |
| `MFD_TI_AM335X_TSCADC` | `n` | Non-target hardware; no requested runtime change |
| `LZ4HC_COMPRESS` | `y` | Hidden provider symbol; its stock F2FS/consumer path is absent, so recover the consumer rather than forcing the library symbol |

`SCHED_TUNE=y` now resolves alongside `UCLAMP_TASK=y` and
`UCLAMP_TASK_GROUP=y`; its previous entry here is resolved rather than aliased.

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
4. Keep the two remaining dependency exceptions under review and keep
   `SCHED_TUNE`/UClamp coexistence verified by full builds and module-ABI
   comparisons.
5. This is a source/configuration audit only; it does not claim runtime support
   for any unimplemented framework.
