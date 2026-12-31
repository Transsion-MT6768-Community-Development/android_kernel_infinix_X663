# X663 clean port — evidence and progress notes

## 2026-12-15 — fresh workspace and audit

- Created `/home/ubuntu/x663-kernel-port-clean-20261215` as a new directory.
- No prior VM project, extraction, source, output, log, or notes are inputs to
  this workflow.
- Inputs recorded: LineageOS `android_kernel_xiaomi_mt6768` URL and the supplied
  Google Drive stock-firmware URL.
- User-supplied stock configuration identifies Linux/arm64 4.19.191,
  `CONFIG_CUSTOM_TRAN_PROJECT="tran_x663"`, and PCBA `tran_pcba_h6915`.
  This configuration still needs independent extraction/verification from the
  freshly downloaded stock kernel before being used as authoritative evidence.
- Stock configuration names Android Clang 11.0.1 (r383902). The baseline should
  use that toolchain or clearly record any deviation.
- Clean tool audit: Python 3.12.3, DTC 1.7.0, GCC 13.3.0, Git, curl/wget,
  unzip, 7z, and simg2img are available.
- Missing from `PATH`: `unpack_bootimg`, `magiskboot`, `vmlinux-to-elf`,
  AArch64 objdump/nm, Ghidra commands, Clang, and `lpunpack`.
- GhidraMCP did not return a successful HTTP response at `127.0.0.1:8080`.
- Upstream `HEAD` is `lineage-24.0` at
  `85cc5350be1217aaec371f296409938e2aa8060e`; advertised heads are
  `lineage-20`, `lineage-23.2`, and `lineage-24.0`. There is no advertised
  `lineage-19.1` head. No branch has yet been accepted as the baseline.

## Build ledger

No build has been attempted in this clean workspace. No source file has been
modified. No hardware values or drivers have been declared verified.

## Fresh extraction and baseline results

- Downloaded and integrity-tested the 3,627,003,140-byte stock archive; all 37
  entries extracted successfully. SHA-256 is recorded in `logs/firmware.sha256`.
- Installed a clean workspace Python environment with gdown 6.5.2 and
  vmlinux-to-elf 1.4.0; cloned LineageOS boot-image tools separately because
  PyPI has no `mkbootimg` distribution.
- Downloaded Android Clang r383902 from the AOSP Android 11 r1 tag; its version
  string exactly matches the stock configuration.
- Extracted stock config independently; it is byte-identical to the supplied
  config. Baseline details and hashes are in `BASELINE_REPORT.md`.
- Decompiled one base FDT and one DTBO FDT from their DT-table containers.
- Reconstructed the stock ELF with a guessed base address of
  `0xffffff8008080000` reported by vmlinux-to-elf. This is tool-reported
  reconstruction metadata, not a newly guessed value.
- Stock-config build failed on missing `gc02m1b_mipi_raw/Makefile`; native
  MT6768 build failed on malformed flashlight Kbuild flags. No kernel source
  file was modified before either baseline completed.
- Full history investigation timed out after repeated Git lazy-fetch/gc
  activity. It provides no positive Selene-history evidence and will not be
  cited as proof that Selene never existed in the repository.

## First verified source fix and successful control build

- Changed `drivers/misc/mediatek/flashlight/Makefile` to use
  `$(addprefix -D,$(MTK_PLATFORM) $(MTK_PROJECT))`, eliminating a bare `-D`
  when `CONFIG_ARCH_MTK_PROJECT` is empty.
- Generic MT6768 build then advanced to an empty-LCM assertion, which is an
  invalid board configuration rather than a reason to add a dummy panel.
- Built `vendor/mt6768_defconfig` plus `lancelot.config` successfully with
  Android Clang r383902. Exit code 0; `Image.gz-dtb` is 13,692,229 bytes with
  SHA-256 `beb7e772fe62e263155844caee3d165da66ed4bc262bb7f0450b4198c46ce3b1`.
  Lancelot DTBO is 129,640 bytes with SHA-256
  `64727064e8c83c10e6b1b53c3c9334fe5663a8b8c8d8f7262eea38aedbbe8528`.
- Committed the generic fix as `bff688530f52130ac551de860e9aebe9e2cc2d00`
  on `lineage-19.1-fix-20261209`, author/committer ALBINsRAJ2025.
- Created `Transsion-MT6768-Community-Development/android_kernel_infinix_X663`
  and pushed a parentless, explicitly documented upstream snapshot plus the
  atomic milestones. The snapshot avoids full-history and shallow-push failures.
  Published commits include `1500a243eaa2` (generic fix) and `fdba0cd77661`
  (AW36515). An earlier invalid credential-piping attempt was not a valid token
  test and was not used for publication.
- Extracted `vendor_a.img` and all 19 stock modules. Their hashes, sizes,
  dependencies, licenses and vermagic are under `logs/stock-modules*`.
- Applied the fresh DTBO to the fresh base DTB with `fdtoverlay` and generated
  `extracted/dts/stock_merged.dts` (6,367 lines). DTC warnings are preserved in
  `logs/stock-merged-dtc.stderr`; they include legacy MTK node-format and
  phandle/gpio warnings and must not be mistaken for newly introduced changes.
- Generated `CONFIG_DELTAS.md` from the requested/resolved Kconfig comparison.
- Reconstructed and wired `flashlights-aw36515.c` from fresh stock evidence.
  Its two project-current tables are decoded in
  `extracted/decompiled/flashlight/aw36515-project-current-tables.txt`.
  `flashlights-aw36515.o` compiles cleanly after renaming a local variable that
  collided with the ARM64 `current` macro. This is object-level verification,
  not a completed full build or hardware test.
- Committed the AW36515 addition atomically; full X663 camera/panel/charger
  work remains open.

## GC02M1B camera milestone

- Decompiled all seven functions in the stock GC02M1B object range. Its 200-pair
  init table and 16-pair gain table are byte-identical to the Merlin GC02M1
  reference, so those values were retained without modification.
- Applied independently verified stock deltas: I2C write address `0x20`, reported
  RAW sensor ID `0x02e1` (chip read `0x02e0`), stock mode writes, custom2 timing
  of 1596 lines at 24 fps, and no Merlin EEPROM object.
- Added a distinct `GC02M1B_RAW_SENSOR_ID` rather than changing the existing
  unrelated GC02M1B mono definition. Wired the driver name and sensor-list entry.
- `gc02m1bmipiraw_Sensor.o` compiled successfully at 249,192 bytes, SHA-256
  `f80af5741becce63f2bc7965ba5e6c11f3b647cb643f986704ff4d0ffeba0911`.
  The only diagnostic in this file is the pre-existing OV13B10 macro redefinition.
- The isolated full target later stopped in unrelated USB20 code. That failure
  is not hidden and is not a GC02M1B result. No camera runtime test has occurred.
- Renamed MT6768 `mt_usb_show_portmode()` to `portmode_show()` to match
  `DEVICE_ATTR_RW(portmode)`. `usb20.o` now compiles successfully in the proper
  isolated target. This is independent of the later PE50 charger API mismatch.
- Integrated the stock PE50 charging API instead of disabling it: added V1
  compatibility includes, completed `charger_manager` PE50 fields, restored
  stock notification values 5..11 verified by decompilation, and built
  `mtk_intf.o` for its required VBUS/wakeup helpers. All PE50 and PCA objects
  compile and their link references resolve. Remaining link failures are
  unrelated display, fingerprint and PCBA symbols.
- Guarded Xiaomi `hqsysfs` PCBA lookup and CN thermal tables to the Xiaomi
  products. X663 retains the charger caller and uses generic thermal tables with
  `PCBA_UNKNOW`, avoiding a fictitious Transsion PCBA provider. Its link error is
  resolved.
- Changed optional `FPC_FINGERPRINT` from default `y` to default `n`. The stock
  config has no FPC option and uses the Transsion fingerprint framework; the
  candidate's default had incorrectly introduced FPC and its Goodix/TEE link
  dependencies. All three FPC-related undefined symbols are gone. Actual
  Transsion fingerprint support is still unresolved.
- Guarded Novatek-only ESD firmware updates with the four existing Novatek
  driver configs. The isolated full target now links and produces a 10,744,425
  byte Image.gz plus modules. This test uses GC02M1B and a native LCM only; it is
  not an X663 boot image and does not validate the missing X663 panels, sensors,
  touch or fingerprint drivers. Appended DTB/overlay generation is disabled,
  matching the separate-DTB stock configuration.

## X663 LCM milestone

- Identified the two stock LCM objects through their LCM_DRIVER name pointers:
  RM692C9 at `0xffffff80087bde68` and ILI7835A at `0xffffff80087bf8d8`.
- Reconstructed 1080x2400 parameters, physical dimensions, four-lane RGB888 DSI,
  ESD items, power/GPIO sequences, and stock init/suspend/resume behavior. Native
  porch/PLL values were not copied into unassigned stock fields.
- Extracted exact 128-byte table entries: RM init 36/suspend 4, ILI init 24/
  suspend 8; 3-entry backlight and 2-entry dim tables; 22-entry HBM sequences;
  RM 3-entry AOD and ILI 8-entry AOD tables. Preserved RM's distinct AOD-exit
  suspend path and ILI's AOD timing/HBM suspend behavior.
- Added `aod_switch_cmdq` and `shutdown_power` callbacks and the
  `tran_disp_lcm_set_aod`/`tran_disp_lcm_shutdown` dispatch functions, matching
  stock struct offsets and signatures. Removed an unused check_status slot to
  keep the stock callback layout.
- Both panel objects, `mt65xx_lcm_list.o`, and `disp_lcm.o` compile cleanly with
  Android Clang r383902. No panel has been powered or display-tested.

## GC6153 serial-YUV milestone

- Reconstructed GC6153's two-register ID read/retry and all 125 inline register
  writes from stock decompilation. Wired its ID, driver name and sensor-list
  entry. The YUV-only full target builds successfully with Android Clang
  r383902. No sensor runtime test has been performed.

## GC6133 serial-YUV milestone

- Reconstructed GC6133's single-register ID read/retry and all 98 inline register
  writes from stock decompilation. Wired its ID, driver name and sensor-list
  entry. The YUV-only full target builds successfully with Android Clang
  r383902. No sensor runtime test has been performed.

## HI1631Q camera milestone

- Reconstructed the 16 MP HI1631Q driver from ten stock functions. Extracted 527
  init pairs, 94 preview/capture30/video/high-speed/slim pairs and 117 capture15
  pairs, plus all five exact crop-info records.
- Matched stock `0x1631` ID and `0x40` I2C write address, RAW_MONO output,
  four-lane MIPI, 640 MHz pclk, 30/15 fps capture and 120 fps high-speed modes,
  shutter/gain/test-pattern/streaming behavior, and recovered feature IDs.
- `hi1631qmipiraw_Sensor.o` and the HI1631Q-only full target build successfully
  with Android Clang r383902. No sensor runtime or power-table validation has
  been performed.
- Corrected GC02M1B's output format to `SENSOR_OUTPUT_FORMAT_RAW_Gr` after
  verifying the stock `SensorOutputDataFormat=2` value. The GC02M1B-only full
  target builds successfully with this correction.

## S5KJN1 registration milestone

- Recovered stock S5KJN1 ID `0x38e1` and I2C write address `0x20`. Compared the
  existing driver's init and mode-setting functions with the stock function
  range; all nine register arrays are byte-identical to stock, including 30
  init pairs, eight mode arrays and the 260-pair custom2 table.
- Added the missing sensor ID, driver name, init declaration and sensor-list
  registration. The sensor, EEPROM and camera power-table objects compile with
  Android Clang r383902. The full stock-configured build advances to final
  linkage, where it stops on the separate missing fingerprint symbols
  `spi_fingerprint`, `goodix_fp_exist` and `uuid_fp`.
- Sensor feature behavior, camera power sequencing and runtime operation remain
  unverified; this is not a boot or camera validation claim.

## Recovered-stock-configuration build milestone

- The full candidate target now builds with Android Clang r383902 using the
  recovered stock configuration. Removed the stale `CONFIG_FPC_FINGERPRINT=y`
  output-tree setting, which predated the FPC opt-in fix and is absent from the
  stock configuration. No stock Transsion fingerprint driver was disabled or
  replaced by FPC.
- Build products: 25,468,928-byte `Image` with SHA-256
  `c284756d8954f3cb87d9487f56edb0fc114678bb0acee12d6cc97e1269482ec0`;
  10,755,059-byte `Image.gz` with SHA-256
  `a03be47c873f11dbe5689b18e95e2b12f078d8c73061030c2a484066655124a1`.
- The build and 12 candidate modules complete, but this is not a bootable-port
  or vendor-ABI validation claim. Stock-only options without candidate Kconfig
  entries remain unimplemented, the stock Transsion fingerprint driver is not
  yet present, DTS/camera power validation is incomplete, and no X663 device
  boot has been attempted.

## Camera power-routing milestone

- Decoded stock camera power structures directly from the reconstructed ELF.
  Recovered MCLK as pin 7, the no-MIPI-switch structure ABI, five stock I2C
  devices, and the extended voltage table with 1.25/1.26/1.27/1.28/1.29/1.30 V
  states. Logical high is state 17 in stock, not state 11 as in the candidate.
- Replaced the candidate camera routing with the exact five stock entries:
  MAIN uses GPIO AVDD/DVDD, SUB uses GPIO AVDD and regulator DVDD, MAIN2 omits
  DVDD, SUB2 uses `kd_camera_hw_bus4`, and MAIN3 uses `kd_camera_hw_bus5`.
  Added the recovered `camera_sub_two` and `camera_main_three` compatibles and
  their probe instances.
- Added exact power-on/power-off states and delays for HI1631Q, S5KJN1,
  GC02M1B, GC6133 and GC6153, including the repeated GC02M1B PDN records and
  GPIO-driven S5KJN1 DVDD/AVDD high states.
- The recovered-stock-configuration full target builds with Android Clang
  r383902. A binary comparison confirms all five custom routing entries, all
  five sensor power records, their terminator, and all five I2C probes against
  stock. New `Image.gz` SHA-256:
  `e348df5af199773ffab6e34b6d1722b056ab93fb06b8129e71d61b5dc0f5f067`.
  Physical regulator, GPIO, clock and camera runtime behavior remains untested.

## X663 DTS and defconfig milestone

- Added `x663.dts` from the freshly merged stock boot DTB and DTBO without
  changing hardware values. Added `x663_defconfig` byte-identical to the
  independently recovered stock configuration and wired the standalone DTB
  into the MediaTek DTS Makefile.
- `make mediatek/x663.dtb` succeeds. DTC emits schema warnings because the
  recovered DTS uses numeric phandles rather than labels; no numeric reference
  was rewritten to silence those warnings.
- Decoding both `stock_merged.dtb` and the rebuilt `x663.dtb` with the same DTC
  produces byte-identical canonical DTS, confirming equivalent nodes and
  properties. Rebuilt DTB size is 152,375 bytes; SHA-256 is
  `9729ff0fd9fb8e1afebf05c56bb8ec0e3f1b8d01ed105118227baa5b35623ca4`.
- A clean `x663_defconfig` plus `olddefconfig` run reproduces `out/stock/.config`
  exactly. This validates source/config integration only; it is not a device
  boot claim.

## Touch and charger audit notes

- Stock FT3158 has a 16-entry chip map and Transsion-specific probe, test and
  upgrade hooks. The FHD Focaltech variant is structurally related but is not
  an exact implementation, so it was not enabled as a substitute.
- Stock RT9471 is v1.0.12 with custom HVDCP20, TC30 and LED-control paths. The
  candidate's v1.0.16 and v1.0.11 implementations are not drop-in matches, and
  the HVDCP20/TC30 framework is absent. HL7138 stock v1.0.7 also differs from
  the available newer public Transsion implementation. No config-only aliases
  or stub drivers were added for these missing chargers.

## S5KJN1 feature-record verification

- Compared the linked S5KJN1 feature data with stock. All eight 32-byte crop
  records, all three 60-byte virtual-channel records, and the complete 460-byte
  PDAF record occur byte-for-byte in the candidate `vmlinux`. No source change
  was required for these records. This closes the structural S5KJN1 data audit;
  sensor runtime remains unverified.

## Clean X663 build and camera diagnostics

- A from-scratch `x663_defconfig` build completes with Android Clang r383902.
  Its `.config` matches `out/stock/.config`, and its DTB remains canonically
  identical to the merged stock DTB. Before the two warning fixes below, the
  clean `Image.gz` SHA-256 was
  `9193b6b84e655a930660433020e0a8d117a311131706b436e0f4406a38705c14`.
- Removed the duplicate `OV13B10_SENSOR_ID` definition and changed the MERLIN
  sensor-list branch to use `defined(CONFIG_TARGET_PRODUCT_MERLIN)`. The full
  build still passes and neither warning remains. Current `Image.gz` SHA-256:
  `f6b271c2e16d97624260186bb988e09bc22eab496b5957e4f95ef1baeb39134e`.
  X663 DTB SHA-256 remains
  `9729ff0fd9fb8e1afebf05c56bb8ec0e3f1b8d01ed105118227baa5b35623ca4`.

## Vendor-module ABI audit

- Compared every `__versions` entry in the seven stock modules that have a
  candidate module of the same name against the clean build's `Module.symvers`.
  Of 911 required symbols, 503 CRCs match, 382 differ and 26 exports are
  missing. The 12 other stock modules have no candidate counterpart.
- Stock vermagic is `4.19.191-g20c2dd72f5fd-dirty`; the candidate is 4.19.325
  with a different local version. Both configurations enable MODVERSIONS.
  Loading stock vendor modules is therefore unsupported and must not be
  attempted by merely overriding vermagic. Full per-module symbol lists are in
  `Documentation/x663/MODULE_ABI_REPORT.md`.

## Transsion AOD command-queue integration

- Recovered `tran_primary_display_setaod` and its two callers in
  `primary_display_lcm_power_on_state`. Implemented the stock normal-stage
  CMDQ path with CONFIG_DIRTY/CABC tokens, command/video-mode branches,
  synchronous/asynchronous flushes, and `aod_switch_cmdq` dispatch.
- Added `CONFIG_TRAN_LCM_AOD_ENABLE`; the recovered defconfig enables it. A
  fresh defconfig application and the full target build pass with Android Clang
  r383902. Disassembly confirms exactly two calls from the LCM power-state
  function to the new helper. No AOD transition has been device-tested.

## OCP81375 structural verification

- Reviewed all 17 stock OCP81375 functions against the native driver: platform
  and I2C probe/remove, work/timer callbacks, open/release/ioctl/strobe paths,
  driver init/uninit, pinctrl, torch/strobe brightness and channel enable.
- Confirmed stock probe values (minimum flash duty 30, maximum torch 500 and
  maximum flash 2000), zero-initialized project tables, 100 ms channel timers,
  3 ms brightness delays, boost/timing writes `0x09`/`0x1f`, torch enables
  `0x09`/`0x0a`, flash enables `0x0d`/`0x0e`, and the keep-state read/modify
  paths. The existing source needs no change; this is structural evidence, not
  a flashlight runtime test.

## Charger-class stock ABI milestone

- Extracted callback offsets directly from 111 stock `charger_dev_*` wrappers
  and reconstructed the 0x390-byte stock-compatible `charger_ops` region.
  Candidate-only HVDCP hooks remain after that region rather than changing the
  shared offsets.
- Added the direct-charging fields, DP/DM controls, `dpdm_ctrl_status`, ADC/FOD
  hooks, boost/status controls and VAC/WDT fields in their stock positions.
  Implemented and exported 16 missing wrappers for DP/DM, I2C switching, TC30,
  boost, soft reset, STAT, VDPM, current analysis and power-ready status;
  `set_boost_current_limit` already existed and was not duplicated.
- All 111 recovered wrapper offsets match the generated structure. The full
  target builds and all 16 new exports occur in `Module.symvers`. This supplies
  charger-driver prerequisites only: RT9470D, HL7138 and the HVDCP20/TC30
  algorithms are still not ported or hardware-tested.

## RT9470D primary-charger milestone

- Based the driver on the closer RT9471 1.0.11 implementation and recovered the
  stock 1.0.12 behavior: reset auto-AICR/WDT order, primary DP/DM/LED GPIOs,
  registration/error cleanup, direct-I2C DP/DM sequencing, MT6358 recovery,
  STAT inversion, OTG status and D-variant external charger detection.
- Added `CHARGER_RT9470D`, `MTK_HVDCP20_SUPPORT` and `MTK_TC30_SUPPORT`, plus
  the DM/manual-mode registers. Updated the older file to stock pointer-based
  wakeup sources and the candidate PMIC/charger APIs. The full stock-configured
  target builds and the linked driver reports `1.0.12_MTK`.
- Compared the linked `rt9471_chg_ops` table against stock: all 49 non-null
  operation slots resolve to the same functions, including HZ and
  `mtk_ext_chgdet`. This is structural verification, not physical charger or
  algorithm validation. The HVDCP20/TC30 algorithm implementations remain
  separate pending work; no charging test has been performed.
- Current `Image.gz` SHA-256:
  `cff4e140e41ded12c17c740728e833d36df7010417fa4fd4e93b69c9a47cc54f`.

## RT9470D charger milestone

- Rebased the driver on the closer RT9471 v1.0.11 implementation and matched
  stock v1.0.12 behavior: reset auto-AICR/WDT order, primary DP/DM/LED GPIOs,
  registration/error cleanup, direct I2C and wakeup-source APIs, and stock
  80-second post-DT watchdog default.
- Added the recovered HVDCP20/TC30 direct operations, DP 0.6 V sequencing,
  hidden-mode register writes, MT6358 recovery values, STAT inversion, OTG
  status, power-ready and external BC1.2 detection with the exact 16-entry
  `TC_PORT_STAT` map. Added `CHARGER_RT9470D`, `MTK_HVDCP20_SUPPORT` and
  `MTK_TC30_SUPPORT` to Kconfig.
- The full target builds with Android Clang r383902. Comparing the linked
  operation table against stock by function address finds zero mismatches in
  all 49 non-null slots. `Image.gz` SHA-256:
  `cff4e140e41ded12c17c740728e833d36df7010417fa4fd4e93b69c9a47cc54f`.
- This validates structure and callback integration, not charging hardware.
  HVDCP20/TC30 algorithms and physical charger tests remain pending.

## HL7138 divider-charger milestone

- Integrated the stock-version `1.0.7_MTK` HL7138/HL7139 driver and enabled
  `CHARGER_HL7138`. The compatible strings match the enabled stock nodes at
  I2C addresses `0x5d`, `0x6f` and `0x55`; these nodes do not establish which
  physical charging variant is populated.
- Recovered the older stock behavior rather than retaining newer reference
  additions: reset-sensitive initialization, clear-status value `0x50`,
  unconditional level-shifter setup, 12–15 ms ADC settling, TDIE conversion,
  conditional ADC disable, HL7138-only plug-out reset, VBUS high/low fault
  callbacks, and stock probe cleanup without the writable register sysfs file.
- Added stock `ADC_CHANNEL_TSBUS` mapping and registered charging enable in
  `enable_direct_charging`, as proved by the stock operation table. Removed
  reference-only plug-in, run-spec, UCP and individual DP/DM callbacks.
- The full stock-configured target builds with Android Clang r383902 without
  HL7138 warnings. The linked operation table comparison reports 19 non-null
  slots and zero mismatches. Verification logs are
  `logs/x663-hl7138-build-final.log` and `logs/x663-hl7138-ops-final.log`.
- Current `Image.gz` SHA-256:
  `4195dd544ea6f830f9572d4402b3a3dee8a5d2eca3754523c25b5edc4ac38602`.
  This is build/structure validation only; divider charging and the active
  hardware variant have not been tested on an X663.

## LCM shutdown and power-path audit

- Re-read both stock `lcm_shutdown_power` implementations. Each selects LCM
  reset low, waits 5 ms, and selects the RW6582 reset-low state; the candidate
  RM692C9 and ILI7835A callbacks already perform the same operations. The
  stock init/suspend/resume power callbacks also match the corresponding DTS
  GPIO states and 10 ms resume delay already present in the candidate.
- Scanned every AArch64 direct branch in the stock kernel LOAD segment for
  `tran_disp_lcm_shutdown`, checked stock-module undefined symbols, and checked
  for an exported-symbol entry. No in-kernel caller, module dependency, or
  export was found. The two stock LCM dispatch functions are present in
  kallsyms, but presence alone is not evidence of a shutdown call path.
- Kept the candidate dispatcher and panel callbacks without inventing a new
  caller or changing GPIO timing. `TRAN_LCM_POWER_GPIO` and
  `TRAN_LCM_SHUTDOWN_ENABLE` remain separate Kconfig-classification work.
  This is reachability/structure evidence only; shutdown and display power
  sequencing have not been tested on an X663.

## HVDCP20 and TC30 algorithm-core milestone

- Recovered all 44 named stock algorithm functions from Ghidra and added the
  two stock-style state interfaces. HVDCP20 uses 9 V negotiation and TC30 uses
  7.5 V; both preserve the original 5 V reset reference, two negotiation
  attempts, three reset measurements, 250 ms sequencing, 2 A input limit,
  leave thresholds, retry suppression, wake locks and cross-protocol flags.
- Integrated stock `SwitchCharging` detection order TC30 -> HVDCP20 -> PE20 ->
  PE and runtime start order TC30 -> PE20 -> PE -> HVDCP20. Added plug-out,
  recharge, shutdown, low-current teardown, PE40 conflict teardown, TC30
  cable-out recovery, watchdog kicks and protocol-specific full/reset flags.
  Removed non-stock AICL execution/clamping from this manager variant and
  restored stock EOC device notification and plug-out reset ordering.
- Restored the three-argument OVP helper and stock 11/10.5/20.8 V threshold
  choices, pump uevents, protocol DT parsing and 1 A leave-threshold defaults.
  The `usb_switch` status read follows stock offset `0x100` and returns zero
  when that provider is absent; it does not fabricate a connected adapter.
- Removed the forced 10.5 V maximum, restored stock 6.5 V and PE40 11 V
  defaults, and initialized the existing generic JEITA CC clamp from the real
  `tran,chg_fun` battery-node values. The generic clamp is a safe intermediate
  adaptation, not a claim of stock PCB/LCD/call-state JEITA equivalence.
- Full build passes without new charging-source warnings. All 44 stock
  algorithm symbols are linked and their filtered direct API-call sequences
  have zero mismatches (`logs/x663-hvdcp-tc30-call-sequence-review.txt`).
  RT9470D remains 49/49 and HL7138 remains 19/19 matched. Final build log:
  `logs/x663-hvdcp-tc30-build-core-final.log`.
- `Image.gz` SHA-256:
  `a3ff86c77375ff017786571fff81578ba731be7e08aed75b4f454111e124627e`.
- Still open: the DV2/RFC USB-switch provider and events 12–14, stock
  arbitration gate, PE50-ready states, complete PCB/LCD/call-state JEITA,
  protocol sysfs reporting and all physical adapter/charging tests. This
  milestone is source/binary structural verification, not runtime proof.

## FT3158 touch-core milestone

- Preserved the old SPI driver as `focaltech_spi_touch` and built the FHD-derived
  I2C port from `TOUCHSCREEN_MTK_FOCALTECH_TS`, with `TOUCHSCREEN_FTS=n` and the
  stock `focaltech_touch` directory string. Added the FT3158/FOD/border config
  symbols and removed a duplicate Kconfig source include.
- Replaced the bus layer with stock client-based single-transfer I2C methods,
  including register helpers and HID-to-standard recovery. Installed all 16
  stock chip-map records, including FT3158-specific `0x89` and `0x8a`, without
  retaining the FT3528 chip assumption.
- Matched 2.9 V `vtouch` setup, VDD pinctrl control, 100/300 ms ID polling,
  700 ms HID recovery delay, reset timing, charger notifier, release-all,
  suspend/resume and doze behavior. Added stock input/FOD key handling, wakeup
  events, the 256-bit gesture support map, ID translation, proc interfaces,
  panel-aware vendor selection and firmware-version attributes.
- Firmware upgrade is disabled at initialization and all common write entry
  points because five stock upgrade routines and the exact firmware/PRAM images
  are not yet integrated. Factory test is also deferred. No sample firmware or
  unrelated PRAM image is used.
- Full stock-configured build passes with no FT3158 warnings. All 35 checked
  core symbols are linked (`logs/x663-ft3158-core-symbols.log`). Final build:
  `logs/x663-ft3158-core-final-build.log`; `Image.gz` SHA-256:
  `53ed4e684f50e5bd5d10e3bf56d4766a931fcec9e5bbf8ad55de5dc4db9e1e97`.
- This is source/structure validation only. Touch input, IRQs, suspend/FOD,
  panel-vendor reporting, upgrade and factory test have not been exercised on
  an X663. Exact upgrade/test work and `focaltech_customize_input_init` call-path
  review remain open.

## Transsion fingerprint framework milestone

- Added the Transsion Kconfig contract and framework, preserving the old SPI
  driver separately from the FT3158 touch driver. Added stock SPI mode 0,
  4 MHz setup, power/pinctrl/DTS parsing, input registration, misc/proc/sysfs,
  netlink, IRQ and FB notification paths.
- Corrected the public framework to stock probe order: resource initialization
  and power callbacks precede DTS parsing, followed by SPI clock enable and
  mandatory chip detection. Removed later BIO-netlink, fallback-vendor and
  optional affinity behavior rather than presenting them as stock behavior.
- Implemented stock `cf_spi_transfer` and `sif_spi_transfer` raw-SPI ID reads.
  Chipone uses 2 ms/5 ms reset timing and Silead uses 5 ms/3 ms. Added the two
  X663 vendor operation tables, `chipone_tee` and `silead_tee`, plus proc and
  vendor-specific FB callbacks. Other stock vendor families are not claimed.
- Full build passes without fingerprint warnings. All 13 checked framework
  symbols are linked (`logs/x663-tran-fp-symbols.log`). Final build:
  `logs/x663-tran-fp-final-build.log`; `Image.gz` SHA-256:
  `35cc6378f913349af757b245cee3a28ce450ec4049a0549f644156dad13d9c60`.
- This is source/structure validation only. No physical chip was detected and
  no TEE enrollment/authentication, IRQ, vendor proc or suspend/resume flow was
  tested. The exact active sensor remains a runtime question.

## DP/DM stock API correction

- Confirmed from stock instructions that `charger_dev_set_dp_dm` takes only DP
  and DM status arguments; removed the invented `en_rfc_detect` parameter from
  the class wrapper and HL7138 implementation.
- Restored the stock helper's initial writes: `0x19=0/1`, `0x1a=0x80/0xc0`,
  `0x16=0x38/0x38`, `0x16=7/7`, `0x19=0x80/0x80`, and `0x1a=0x20/0x20` before
  DP/DM selection. Full build passes and both RT9470D (49/49) and HL7138
  (19/19) operation tables remain unchanged.
- `Image.gz` SHA-256:
  `5185da9c483e169da9a54ff47f14a4578fdef8caefd31a6ef0b53beef9ce8ddc`.

## Transsion USB-switch and DCP/RFC milestone

- Added `TRAN_CHARGER_USB_SWITCH` and the stock built-in-switch probe, power
  supply, notifier and TA-status paths. Preserved the stock layout through
  compile-time assertions for `cfg`, notifier, pinctrl, TA status and built-in
  flag offsets, including the `0x100` status byte used by `dcp_get_ta_status`.
- Implemented built-in DP/DM adapter detection with exact 15/19/20 ms delays,
  reset/recovery, `dcp_reset_rfc`, and the stock `0x311` boot-mode mask.
  External-switch pinctrl/GPIO paths are present only where recovered behavior
  was clear; the X663 built-in node uses no external switch GPIO.
- Added stock charger events 12–14 and the DCP/RFC arbitration gate. TC30,
  HVDCP20, PE20 and PE detection now remains disabled until the USB-switch path
  sets the manager arbitration flag; plug-out clears it and the RFC reset flag.
- Full build passes without USB-switch warnings and all layout assertions hold.
  RT9470D remains 49/49 and HL7138 remains 19/19 matched. Final build:
  `logs/x663-usb-switch-final-build.log`; `Image.gz` SHA-256:
  `2f8ea22dc9ae534c0316b5ce4af8901bf4f665b0785a47f1478e8a83e5aa38c9`.
- This is structural verification only. No physical DCP/RFC adapter was tested,
  and PE50 states, full JEITA and protocol reporting remain open.

## PE50 charging-state milestone

- Added stock PE50 ready/start/running states 14 and 15. PE50 readiness takes
  precedence over PE40 and disables PE20, PE, HVDCP20 and TC30 before starting
  the algorithm. Start failure restores `CHR_CC`; stopped/running completion
  restores ordinary charger-current programming and `pe5.online = false`.
- Implemented `pe50_set_chg_para`: normal starts use `battery_cv` and
  `termination_current`; running DV2 sessions use `dv2_chg_cv` and
  `dv2_chg_eoc`. Added stock IR/compensation, termination, DV2 and wireless DT
  fields and their recovered defaults, plus `charger_dev_set_comp_ir/iv`.
- Added PE50 thermal and SW-JEITA CV updates, capacity-test gating, and the
  stock `PUMPSTAT=1` notification for non-wireless entry. Existing direct
  protocol callbacks remain unchanged at 49/49 and 19/19.
- Full build passes without PE50 warnings. Final build:
  `logs/x663-pe50-build.log`; `Image.gz` SHA-256:
  `c1f933fd6b776c9e6891a8229d0fa1c85a99f6485f437f8e2bef0fd24217e6d7`.
- This is structural validation only. PE50 hardware negotiation, complete
  JEITA behavior and protocol reporting remain unverified.

## Charger protocol-reporting milestone

- `Pump_Express` now returns stock values: DCP/RFC TA 2, direct-protocol fast
  status 2, PE40/PE50/PDC 1, or the cached default. Wireless fast-charge result
  3 remains inactive because no provider is present.
- Added `Charger_Type`: DCP/RFC 9, direct fast status 10, otherwise the BC1.2
  charger type. Added `tran_charger_full` with stock no-op store behavior.
- Recovered `mtk_pe20_get_fast_status` and `mtk_pe_get_fast_status` as the
  protocol-enabled flag and exposed PDC readiness through the existing class.
- Full build passes without reporting warnings. Final build:
  `logs/x663-charger-reporting-build.log`; `Image.gz` SHA-256:
  `2a4b96945e0bf12a690572020f9e3b79d1f582d34823d965b61549fce381c045`.
- Reporting is structurally verified only. Complete JEITA and physical adapter
  behavior remain unverified.

## Full Transsion JEITA milestone

- Replaced the generic current clamp with stock `set_jeita_charging_current`.
  The helper uses actual `tran,chg_fun` values for all five temperature states,
  protocol-specific TA 9 V/7 V input currents, PDC/PE/HVDCP20/TC30 arbitration,
  PCB thermal reduction and call-mode 1.2 A limiting.
- Added stock `change_current_by_temp`, `change_current_by_pcb_temp` and
  `change_current_by_call_stats`, including minimum-current handling and the
  invalid-temperature sentinel. LCD-specific throttling remains inactive because
  X663 does not enable `en_lcd_on_tml`.
- Stock current selection now applies JEITA before charger programming and no
  longer runs the non-stock AICL or generic call-mode clamp.
- Full build passes without JEITA warnings. All five checked symbols are linked
  (`logs/x663-jeita-symbols.log`). Final build: `logs/x663-jeita-build.log`;
  `Image.gz` SHA-256:
  `ea23cc3358c1744c3d852253f65b9a5313cbc0ffcefe564fe532c49c857ab4ff`.
- This is source/structure validation only. Temperature-dependent physical
  charging, adapter detection and thermal throttling have not been tested.

## MT6768 and Transsion audio milestone

- Corrected the sound-card probe to use stock `mtk_spk_update_info` and bind
  `mediatek,speaker-codec` through `snd_soc_of_get_dai_link_codecs`, while
  excluding the speaker output/reference links from the generic codec assignment.
- Recovered the exact merged-DTBO audio values: main GPIO166, dual-speaker
  GPIO151 and PA-type GPIO80. AW normal/speech/receiver pulse counts are 2/2/6;
  FS counts are 6/6/3. The candidate `x663.dts` node is identical to stock.
- Added stock AW/FS runtime selection, single/dual-speaker pulse generation,
  sound-event handling, loopback/2-in-1 control and the four enum mixer controls:
  `Tran_2N1_Speaker_Switch`, `Tran_LoopBack_Switch`,
  `Tran_MidTest_LoopBack_Switch` and `Tran_Amp_PA_Type`.
- Preserved recovered 2/10 microsecond pulses, 300 microsecond FS setup,
  500 microsecond shutdown/initialization delays, 5/40 ms sleeps and the
  factory-test sequence of forty 1 ms delays. No audio GPIO or timing was guessed.
- Full build passes without audio warnings (`logs/x663-audio-transsion-build.log`).
  All 12 checked functions are linked and have zero functional direct-API-call
  mismatches (`logs/x663-audio-transsion-calls.log`). The sole raw count delta is
  Clang merging two mutually exclusive PA-type `printk` sites in the probe.
  `Image.gz` SHA-256:
  `3f109aef8062ccfef2bdb01da5a0d059ab67287d7b4ff9ec788680fc1dc3e32e`.
- This is source/structure validation only. The GPIO80-selected amplifier type,
  physical playback/capture, loopback and factory-test behavior remain untested.

## Current Kconfig and framework-gap classification

- Regenerated the delta audit against the actual final `.config`: 215 requested
  symbols are absent from candidate Kconfig, including 103 non-`n` values.
  Classified those 103 as 16 active unconditional implementations, one native
  equivalent, ten guarded consumer groups, four metadata-only values and 72
  symbols with no candidate consumer.
- Added no empty aliases. AEE/MMProfile providers are absent, standard JEITA
  must not be enabled as a second charging policy, and `SCHED_TUNE` remains a
  separate UClamp/ABI decision. The 34 stock-`n`, candidate-`y` defaults are
  recorded for a future dependency and module-CRC review.
- Full evidence: `logs/x663-current-config-differences.json`, `.tsv` and
  `logs/x663-current-config-references.log`. This documentation-only milestone
  changes neither source nor the last verified image.

## Transsion battery-aging milestone

- Added the stock `tran,chg_aging` platform driver with `AGING_FG`,
  `ESTIMATE_RATE`, `AGING_CALCULATE`, `AGING_RESET` and `PLUG_TIMES` attributes,
  all mode `0664`. Implemented the four uevents, no-op stores, table lookup and
  reset search behavior, `tran_aging_mode=` and `rtc_flag_write=` boot parsers.
- The exact 4x500 signed 32-bit table was recovered from stock address
  `0xffffff80098224f0`. Source and linked-table SHA-256 are both
  `69010389a507fcd9e0836259626e6d478df30df53dcfd4ffe95033cde515a1d6`.
- Connected the real stock dependencies: `fg_cust_data.aging_sel`, the four
  zero-valued module properties, `tran_Q_diff=5000` for each battery ID,
  `battery_fg_aging()` in `fg_drv_update_hw_status()`, and the charger type from
  `mt_get_charger_type()`. `TRAN_BATTERY_AGING` now has real consumers and
  resolves to `y`; `TRAN_CHARGER_AGING_SUPPORT` remains unaliased.
- Full build passes without aging warnings (`logs/x663-tran-aging-build.log`).
  All 16 checked functions have zero functional direct-API-call mismatches;
  only diagnostic `printk` sequences differ (`logs/x663-tran-aging-calls.log`).
  Attribute records and linked table bytes also match stock. `Image.gz` SHA-256:
  `7e6730a976fe9031af0a27cc147032ad999380799d36561e43636a0b635b1fd0`.
- This is source/structure validation only. Physical gauge/aging behavior and
  userspace state handling are untested. The larger `tran_battery` probe,
  `tran_ctl_aging_capacity`, and saletool paths remain separate work.

## Stock-disabled configuration selector cleanup

- Removed MediaTek parent selectors that forced 32 stock-disabled options on,
  including `BT`, `BLK_CGROUP`, `EROFS_FS`, unused HID force-feedback support,
  network features and unused crypto implementations. Also removed four related
  candidate-only selectors and made `PLAYSTATION_FF=n` explicit. This is a
  parent/dependency correction, not 34 ineffective defconfig edits.
- Two evidence-based exceptions remain: `JUMP_LABEL=y` is required by this
  kernel's LSE-atomic path, and `CRYPTO_ZSTD=y` is required by the candidate
  IncFS implementation. Disabling jump labels was tested and rejected because
  it removed stock-required `ARM64_LSE_ATOMICS=y`.
- The final configuration has 70 before/after value changes and zero stock
  non-`n` regressions (`logs/x663-config-drift-resolved.log`). Only
  `JUMP_LABEL` and `CRYPTO_ZSTD` remain in the original 34-symbol drift class.
- Full `Image.gz modules` build passes (`logs/x663-config-drift-build.log`);
  12 modules build with seven stock-name matches. The stock ABI result is
  unchanged: 911 required symbols, 503 exact CRCs, 382 different CRCs and 26
  missing exports. Stock modules remain unsafe to load.
- `Image.gz` SHA-256:
  `4b7d5e382c6173f23dac86c77100465973de9694c589d6ec0c2150383cff86ad`.
  This is build/config/ABI validation only, not a boot or runtime claim.

## Transsion battery-control core milestone

- Added the stock `tran_battery` platform driver, all 11 mode-`0664` attributes,
  the write-only `/proc/tran_chg_limit_current/limit_current` interface and the
  `otg_ftm` character device with stock commands `0x40046b0f` and `0x40046b10`.
  `tran_set_current` remains show-only. Driver and proc/char-device records were
  checked in the linked image.
- Integrated primary-charger and power-supply notifier handling, OTG/meta
  pinctrl states, low-battery OTG shutdown, extcon `USB-HOST` state and the
  `tran_get_otg_state()` helper. No boost-status substitute is used.
- Added capacity-test and aging-mode control at the stock
  `swchg_turn_on_charging()` call site. `TRAN_CHARGER_DIR` and
  `TRAN_CHARGER_AGING_SUPPORT` now have real consumers and resolve to `y`.
  JEITA PCB debug mode now uses its own store flag, and call-state limiting uses
  stock `tran_bat_temp` rather than the unrelated `call_mode` symbol.
- Full `Image.gz modules` build passes (`logs/x663-tran-battery-build.log`). All
  36 recovered functions are linked with zero unclassified API mismatches;
  remaining call deltas are moved JEITA DT reads, omitted diagnostics, compiler
  call merging/inlining and source-version memory wrappers. All 11 attribute
  records match stock. Module CRC totals remain 911/503/382/26 and stock modules
  remain unsafe to load.
- `Image.gz` SHA-256:
  `d5b81c628e8898b909abee8fff431825f2749e3e427fef11607943a733aa0244`.
  Physical OTG, capacity tests and charging behavior are untested. Saletool and
  the remaining OTG LPO/SW-OTG framework options are not claimed as ported.

## MT6358 fuel-gauge parser and battery-table audit

- Compared the complete stock `fg_custom_init_from_dts()` property sequence and
  added the missing `CAR_TUNE_VALUE`, optional RBAT/NTC table, and
  `VIR_OLDOCV_DIFF_EMB` reads. NTC entries are consumed only when both stock
  RBAT properties exist, as in the stock parser.
- Preserved the stock unclamped battery ID for `Q_MAX_SYS_VOLTAGE_BAT%d` and
  `PSEUDO1_IQ_OFFSET_BAT%d`; profile-table selection keeps its separate clamped
  ID. Existing multi-temp `PMIC_MIN_VOL` and `POWERON_SYSTEM_IBOOT` overrides
  remain inactive for X663 because `MULTI_TEMP_GAUGE0=1`.
- Added the stock aging-mode reset for virtual OCV/FGC-FGV thresholds. The X663
  battery node is byte-identical to stock and all five 300-cell profile tables
  match. Every stock parser property is now covered
  (`logs/x663-fuel-gauge-properties.log`). QMax remains 5000 for all four IDs.
- Full `Image.gz modules` build passes (`logs/x663-fuel-gauge-build.log`).
  Module CRC totals remain 911/503/382/26 and stock modules remain unsafe to
  load. `Image.gz` SHA-256:
  `965e2f7bb5158f907a0b45b222d1dc96dcdb03f36f4d6efd5c36bc3b5f4ffdf8`.
- This is source/structure validation only. Physical battery-ID selection, NTC,
  gauge accuracy and charging behavior remain untested.

## Transsion saletool and after-sale analysis milestone

- Added `saletool_fg_accumulative()` to the stock gauge update path and
  `saletool_fault_analysis()` to `charger_routine_thread()`, with exact boot-mode,
  charger-type, low-VBUS and VDPM checks and all five event classes.
- Saved pre/post-JEITA input and charging current limits in
  `swchg_select_charging_current_limit()` and preserved stock event decisions.
  Added `tranlog_data_upload()` and the variadic `tranlog_local()` and
  `tranlog_setnv_s32()` callback wrappers.
- Recovered `g_tranlog_operation` from `trancare.ko` registration: `setnv_s32`
  offset 16, `dump` offset 136 and `dump_trigger` offset 144. The operation
  structure is exported for a future native provider; no backend is claimed and
  `TRAN_TRANLOG` remains unaliased. `TRAN_AFTER_SALE_TOOL` now has real consumers.
- Full `Image.gz modules` build passes (`logs/x663-saletool-build.log`). All five
  recovered functions have zero unclassified API mismatches. Module CRC totals
  remain 911/503/382/26 and stock modules remain unsafe to load.
- `Image.gz` SHA-256:
  `43e08dc1278a68a94769132010d67056d033a7ff38018534194b766baa6a278c`.
  Physical fault reporting, NVRAM contents and the native `trancare.ko` backend
  remain unimplemented or untested.

## Gauge timer and dynamic wake-period milestone

- Retained the stock `get_dynamic_period()` implementation with `__used` and
  `noinline`; linker GC previously discarded it and left SPM's weak 5401-second
  fallback. `__spm_get_wake_period()` now calls the gauge implementation with
  its stock 10–4800 second range and timer-list state.
- Aligned `gtimer_start_timer()` with stock `hrtimer_start_range_ns()` behavior.
  The probe, start/stop list handling, thread, wake/suspend and PM paths were
  compared against the recovered binary.
- Full `Image.gz modules` build passes (`logs/x663-gauge-timer-build.log`). All
  16 checked gauge-timer functions have zero direct-call mismatches
  (`logs/x663-gauge-timer-calls.log`). Module CRC totals remain 911/503/382/26
  and stock modules remain unsafe to load.
- `Image.gz` SHA-256:
  `87fd42298f401d7dd95e82e63a5b2f3d8b6d0800e62d63d6a338c84c8a78906f`.
  Physical suspend/wake and fuel-gauge timer behavior remain untested.

## AuxADC battery-ID detection milestone

- Enabled `MTK_GET_BATTERY_ID_BY_AUXADC` with a real IIO/gauge dependency so the
  existing auxADC implementation is used instead of the fixed profile fallback.
- Corrected it to stock X663 behavior: `id_volt = raw_adc * 1000`, with ID0 below
  150000, ID1 below 1000000, ID2 below 1400000 and ID3 as the fallback. Removed
  the Xiaomi voltage scaling and two-range threshold table.
- Full `Image.gz modules` build passes (`logs/x663-battery-id-build.log`). The
  linked `fgauge_get_profile_id()` has zero functional API mismatches; only
  diagnostic logging differs. Module CRC totals remain 911/503/382/26 and stock
  modules remain unsafe to load.
- `Image.gz` SHA-256:
  `c0afa5d31151edef5d17e923b1c9bda8f585f3af408f440ae6f94c9e24f9211a`.
  Physical battery-ID voltage and selected profile remain unverified.

## Charger-type retry and TA-status notifier milestone

- Added `TRAN_CHG_TYPE_DETECT_RETRY` with a real USB-switch consumer. A
  `NONSTANDARD_CHARGER` result now clears `ta_online`, forcing a fresh stock
  detection sequence on the next power-supply event.
- Restored the plug-out `POWER_SUPPLY_PROP_TECHNOLOGY` update so userspace sees
  the cleared TA status as well as the new state after a successful detection.
  The existing single retry in `tran_usb_switch_ctl()` remains unchanged.
- Full `Image.gz modules` build passes (`logs/x663-chg-type-retry-build.log`).
  Only diagnostic and compiler-merged call sites differ: Clang shares the
  plug-in/plug-out property call while both paths still publish TA status.
  Module CRC totals remain 911/503/382/26 and stock modules remain unsafe to load.
- `Image.gz` SHA-256:
  `e5d0384936141b15a03ccd8970f09da2dbc69748d0eda08df3a8661c9136f801`.
  Physical nonstandard-adapter detection and retry behavior remain untested.

## Arm64 LL/SC vendor-export milestone

- Restored 77 stock-named out-of-line atomic operations using the existing
  LL/SC assembly bodies, stock `long` prototypes and the required
  register-preservation compiler flags. Existing inline LSE/LL-SC selection,
  `CONFIG_ARM64_LSE_ATOMICS=y` and `CONFIG_JUMP_LABEL=y` remain unchanged.
- The candidate and stock 77-name atomic sets are identical. All eight atomic
  symbols required by stock modules have exact stock CRC matches, resolving
  17 references: four in FM radio, five in WLAN and eight in WMT.
- Full `Image.gz modules` build passes (`logs/x663-atomic-ll-sc-build.log`).
  Vendor totals are now 911 required, 520 exact CRCs, 382 different CRCs and
  9 missing exports. The remaining missing groups are four FM helpers,
  `nla_parse`, `update_userlimit_cpu_freq`, and three AEE functions. An
  experimental `nla_parse` wrapper was excluded because its current parser
  internals and CRC do not match stock.
- `Image.gz` SHA-256:
  `f3ab3a2205f52b95e3ebe2ef20c877f51b43fb2457349dd149ea2560c51de305`.
  Stock modules remain unsafe to load; atomic and module runtime behavior on
  X663 hardware remains untested.

## FM/WMT GPIO and module-init milestone

- Recovered `fm_gpio_func_init()`, `FM_GPIO_FUNC_ENABLE()` and
  `FM_GPIO_FUNC_DISABLE()` from stock `wmt_drv.ko`: exact `fm_gpio_func_0` and
  `fm_gpio_func_1` lookups, pinctrl selection, return behavior and plain-C
  prototypes. Both state names are present in the recovered X663 DTS.
- Restored the stock two-argument no-op `mark_nfbd_module_errorcode()` export.
  No replacement fault-reporting backend was invented. FM power-on now performs
  one-time GPIO initialization and successful power-on/off selects the matching
  state; the two stock module-init error paths call the marker with `(4, 1)` and
  `(4, 2)`.
- All four exports have exact stock CRC matches. All four WMT functions and
  both FM power functions have zero non-logging direct-call differences.
  Module init differs only by stock's out-of-line `__ll_sc_atomic64_or` versus
  the candidate's inline atomic bit set. Full `Image.gz modules` build passes
  (`logs/x663-fm-wmt-build.log`).
- FM radio now has zero missing exports. Vendor totals are 911 required,
  524 exact CRCs, 382 different CRCs and 5 missing exports; the remaining
  missing symbols are `nla_parse`, `update_userlimit_cpu_freq` and three AEE
  functions. `Image.gz` SHA-256:
  `4bad8c9d05936b4d8b3827207e704a4a5e1095dcd47416214c5bf9159136923d`.
  FM pinctrl, radio and stock-module runtime behavior remain untested.

## CPU isolation prerequisite milestone

- Restored the real MediaTek scheduler-isolation framework instead of using
  the GKI `-EINVAL` stubs. The implementation is built as a separate scheduler
  extension translation unit and keeps the current EAS/RT/fair algorithms
  intact.
- Restored the isolation cpumask, sysfs state, stop-CPU migration path,
  isolated-task detach/attach, NOHZ-mask clearing, topology group-weight
  update, load-migration accounting and trace event. Hotplug and migration
  entry points use the stock extension signature while non-extension builds
  retain the existing path.
- All 13 stock-present isolation symbols are present, including
  `sched_isolate_cpu`, `sched_unisolate_cpu` and `sched_unisolate_cpu_unlocked`.
  The full `Image.gz modules` build passes
  (`logs/x663-isolation-build.log`); module ABI totals remain 524 exact,
  382 mismatched and 5 missing. `Image.gz` SHA-256:
  `3df8630c5f96c06e892aa3f3e08ff9ad3216c2cd59abfbd04adbd5e556cffe31`.
  Runtime isolation behavior remains untested.

## CPU user-frequency control milestone

- Restored the stock `cpu_ctrl` framework, load tracker, CFP provider and
  performance-manager procfs integration from the pre-cleanup scheduler
  history. `MTK_LOAD_TRACKER` and `MTK_CPU_CTRL_CFP` resolve from the existing
  X663 defconfig with `MTK_PPM` disabled.
- Restored the real PPM user-limit policy and its supporting PPM policy
  sources rather than adding an empty alias. `update_userlimit_cpu_freq`
  matches the exact stock module CRC `0xdfc098aa`; the stock-present CPU
  control, CFP and load-tracker symbols are all present.
- Full `Image.gz modules` build passes (`logs/x663-cpu-ctrl-build.log`).
  Vendor totals are now 911 required, 525 exact CRCs, 382 different CRCs and
  4 missing exports; the remaining missing symbols are `nla_parse` and three
  AEE functions. `Image.gz` SHA-256:
  `c80e3232c9b28c8737a85bfe5d03fc33cf97a5b7c8548aa7941773bf441ffc3b`.
  Frequency-control runtime behavior remains untested.

## AEE exception framework milestone

- Restored the final pre-removal MediaTek AEE/AED/MRDUMP framework from the
  matching vendor history, including the AEB warning/exception dispatch,
  printk-too-much detection, reboot-reason reporting, module save helper,
  MRDUMP mini/coredump paths, hang detection and scheduler debug dump.
- Adapted only removed kernel APIs: current `mmap_read_lock()`,
  `get_kernel_nofault()`, and the stock `aee_wdt_zap_locks()` printk helper.
  The stock AEE configuration resolves to `MTK_AEE_FEATURE=y`,
  `MTK_AEE_AED=y`, `MTK_AEE_IPANIC=y` and `MTK_AEE_HANGDET=y`.
- All three stock AEE exports have exact CRC matches:
  `aed_combo_exception_api` (`0x4af93671`),
  `aee_is_printk_too_much` (`0x29c37d82`) and
  `aee_kernel_warning_api_func` (`0xdb976d85`). Full `Image.gz modules`
  build passes (`logs/x663-aee-build.log`).
- Vendor totals are 911 required, 528 exact CRCs, 382 different CRCs and
  1 missing export (`nla_parse`). `Image.gz` SHA-256:
  `21d3bfb7f7e88570dc3ae1e9f7383f0b70fb71765ce4bd10a4c0a7d3d4568087`.
  AEE crash/dump runtime behavior remains untested.

## Stock netlink parser compatibility milestone

- Added a self-contained `nla_parse` compatibility translation unit using the
  stock-era netlink header types and the exact pre-strict parser body. The
  current strict inline `nla_parse` API remains unchanged for in-tree callers.
- `nla_parse` matches the stock CRC `0x43dae11a`. The vendor ABI audit now
  reports 911 required symbols, 529 exact CRCs, 382 different CRCs and
  **zero missing exports**. The remaining 382 CRC differences and the
  vermagic mismatch still prevent loading stock modules; no CRC was forced.
- Full `Image.gz modules` build passes (`logs/x663-nla-parse-build.log`).
  `Image.gz` SHA-256:
  `141a5dbf37b61eb8aa0412d22ada069da77a604830edc16e2d85cf7407b30cce`.
  Runtime behavior and hardware validation remain untested.

## Configuration audit refresh

- Regenerated the configuration delta audit after restoring CPU control,
  load tracking, AEE and scheduler isolation. Kconfig gaps fell from
  209/97 (all/non-`n`) to 202/91, and `MTK_AEE_*`, `MTK_LOAD_TRACKER`,
  `MTK_CPU_CTRL_CFP` and `MTK_AEE_HANGDET` now resolve with real consumers.
- Remaining gaps are classified without empty aliases; the guarded-provider
  section is reduced to its seven genuinely missing providers and the
  no-consumer list contains 64 leads. Full `Image.gz` build was unchanged by
  this documentation-only audit.

## MMProfile provider milestone

- Restored the real `drivers/misc/mediatek/mmp` provider, its virtual-file
  interface and stock Kconfig/Makefile integration from the commit immediately
  before `mediatek: mmp: Remove mmprofile driver`.
- `MTK_MMPROFILE_SUPPORT=y` and `MMPROFILE=y` resolve from the X663 defconfig;
  display, CMDQ, SMI and other guarded consumers are now built against the real
  implementation. All 19 stock-named `mmprofile_*` symbols are present with no
  missing or extra names in that set.
- Full `Image.gz modules` build passes (`logs/x663-mmp-build.log`), with vendor
  ABI totals unchanged at 529 exact CRCs, 382 different CRCs and 0 missing
  exports. `Image.gz` SHA-256:
  `cffdd5df65d89f4167d2e095bedb746588aaddbe9f3ebf8c25ba4c5bc5b61139`.
  MMProfile runtime behavior remains untested.

## MTK printk UART and prefix milestone

- Restored the stock-enabled MediaTek printk framework pieces:
  `mtprintk/mtk_printk_ctrl`, `PRINTK_MTK`, `PRINTK_MTK_UART_CONSOLE`
  and `PRINTK_PREFIX_ENHANCE`. The stock engineering-only log-too-much
  detector and console-lock duration detector remain disabled as on X663.
- Restored the `/proc/mtprintk` control path, per-CPU IRQ/CPU/PID/process log
  prefixing, console gating, and UART/8250 re-enable hooks. The weak
  `set_uartlog_status` symbol and all seven other stock mtprintk symbols are
  present with matching direct-call behavior.
- Full `Image.gz modules` build passes (`logs/x663-mtprintk-build.log`).
  Config gaps fell to 197 absent / 86 non-`n` absent; vendor ABI totals remain
  529 exact CRCs, 382 different CRCs and 0 missing exports. `Image.gz` SHA-256:
  `eabd065aa6a1c20d0b2ee613bdb10442c65bf5289385841e1113f07c6e763bd9`.
  Runtime printk routing/prefix behavior remains untested.

## SELinux AEE warning integration milestone

- Restored the stock `MTK_SELINUX_AEE_WARNING` Kconfig/audit/AVC integration
  and the real `selinux_warning` provider source from the matching historical
  commit. `audit_get_skb()` and the AVC post-audit weak `mtk_audit_hook` call
  are built.
- Preserved the stock vendor-marker build gate for
  `vendor/mediatek/internal/selinux_warning_enable`; that marker is absent, so
  the provider remains unbuilt exactly as in the stock binary (no
  `mtk_audit_hook` implementation or warning strings are linked).
- Full `Image.gz modules` build passes (`logs/x663-selinux-aee-build.log`).
  Vendor ABI totals remain 529 exact CRCs, 382 different CRCs and 0 missing
  exports. `Image.gz` SHA-256:
  `fe1d47ea3a51911688938b1c01297cca23d70982468d52ab81996f6b13d5c14f`.
  Provider/runtime SELinux warning behavior remains untested.

## MTPROF bootprof provider milestone

- Restored the real `drivers/misc/mediatek/mtprof` bootprof driver,
  `include/linux/bootprof.h`, and stock Kconfig/Makefile integration from the
  commit immediately before `Revert "boot: add boot time profiling logger"`.
  `CONFIG_MTPROF=y` now resolves from the X663 defconfig and builds the
  built-in early/device bootprof initcalls.
- All 11 stock bootprof symbols (`mt_boot_finish`, `bootprof_log_boot`,
  `bootprof_initcall`, `bootprof_probe`, `bootprof_pdev_register`,
  `mt_bootprof_switch/write/open/show`, `init_bootprof_buf`,
  `init_boot_prof`) are present with identical function spans to stock.
- Full `Image.gz modules` build passes (`logs/x663-mtprof-build.log`).
  Config gaps fell to 195 absent / 84 non-`n` absent; vendor ABI totals remain
  529 exact CRCs, 382 different CRCs and 0 missing exports. `Image.gz` SHA-256:
  `5dcbac9e1c38c79175709c8caadd822db7ac1b7876f8d44fcf32247ceba84be6`.
  Boot profiling runtime behavior remains untested.

## MTK_LM_MODE large-memory restoration milestone

- Restored the stock `MTK_LM_MODE` Kconfig definition and the default-off
  `DMAUSER_PAGES` test option that an unrelated filesystem-feature revert
  (`04c859a56d5b`) had accidentally removed, together with their stock-era
  `gfp.h` and `page_alloc.c` hooks. `CONFIG_MTK_LM_MODE=y` resolves from the
  X663 defconfig and `CONFIG_DMAUSER_PAGES` stays disabled as stock.
- The stock weak `enable_4G()` symbol is restored with byte-identical
  8-byte code (`mov w0, wzr; ret`) and the existing CCCI/M4U/SPM/rawbulk LM
  consumers compile in their large-memory path.
- Full `Image.gz modules` build passes (`logs/x663-lm-mode-build.log`).
  Config gaps fell to 193 absent / 83 non-`n` absent; vendor ABI totals remain
  529 exact CRCs, 382 different CRCs and 0 missing exports. `Image.gz` SHA-256:
  `ce96e265dc93bae0acb1f6335678dc9665b6b73c39e8c489c2150b04378155da`.
  Physical >4GB DRAM mapping behavior remains untested.

## SW JEITA state-machine initializer milestone

- Restored the stock active-path `sw_jeita_state_machine_init()` function and
  its two callers (probe initialization and the `sw_jeita` sysfs enable
  handler) in `drivers/power/supply/mediatek/charger/mtk_charger.c`. The
  function had been dropped by the Xiaomi charger import in `0958a20e390d`.
- The restored function matches the stock binary exactly in size and
  instruction sequence (0xc0 bytes). `show_sw_jeita` and `store_sw_jeita`
  spans also match stock. The legacy `MTK_JEITA_STANDARD_SUPPORT` guards only
  cover unbuilt gauge-20/legacy charging files on X663, so no empty Kconfig
  alias was added; the active gauge-30 Transsion JEITA path remains in use.
- Full `Image.gz modules` build passes (`logs/x663-jeita-build.log`), with
  vendor ABI totals unchanged at 529 exact CRCs, 382 different CRCs and
  0 missing exports. `Image.gz` SHA-256:
  `78a7ee519d65b2d7376551acb5b82304fe298706db2e3297cda4a490e0d87ad4`.
  Charging runtime behavior remains untested.

## MTK_PERF_OBSERVER provider milestone

- Restored the real `drivers/misc/mediatek/performance/observer` provider tree
  (performance observer core, QoS/FPSGO/NN/XPUFEQ/EARA notifier hubs and the
  MT6768 QoS-bound platform files) together with the stock
  `MTK_PERF_OBSERVER` Kconfig entry and Makefile wiring. `CONFIG_MTK_PERF_OBSERVER=y`
  now resolves from the X663 defconfig.
- All 51 stock-named `pob_*` functions are present with matching symbol
  bindings; the stock QoS-bound helpers (`get_qos_bound`, `qos_bound_init`,
  `register_qos_notifier`) are linked in their stock order. The extras are
  built-in static init/exit helpers that stock discarded from its symbol table.
- Full `Image.gz modules` build passes (`logs/x663-perf-observer-build.log`).
  Config gaps fell to 192 absent / 82 non-`n` absent; vendor ABI totals remain
  529 exact CRCs, 382 different CRCs and 0 missing exports. `Image.gz` SHA-256:
  `9cde2ac445560331aa08ba39103e0a9f8ad0028580546f01d9256708d0cbe94e`.
  Performance observer runtime behavior remains untested.

## MTK_RESYM provider and perf_ioctl restoration milestone

- Restored the stock `drivers/misc/mediatek/performance/resym` provider tree,
  `perf_ioctl` provider and headers, `io_ctrl.h`, the `MTK_RESYM` Kconfig
  entry and Makefile wiring, and the `mtk_blocktag.h` header required by
  `rs_index.c`. `CONFIG_MTK_RESYM=y` now resolves and `init_perfctl()` is
  called from performance-manager init.
- All 10 stock `rsu_*` symbols, 27 of 28 stock `rs_*` symbols and all three
  `perf_rsi_*` plus `perf_rs_index_init` symbols are present, along with the
  stock `perf_ioctl` entry symbols. The one remaining `rs_index_init`/`rsi_*`
  cluster belongs to the later stock blocktag provider revision, which is not
  yet restored (`CONFIG_MTK_BLOCK_TAG` still absent); this is recorded rather
  than emitted as an alias or stub.
- The `mtk_blocktag.h` header is restored only as a type/declaration contract
  for resym; blocktag code is not built until its own provider is restored.
- Full `Image.gz modules` build passes (`logs/x663-resym-build.log`).
  Config gaps fell to 191 absent / 81 non-`n` absent; vendor ABI totals remain
  529 exact CRCs, 382 different CRCs and 0 missing exports. `Image.gz` SHA-256:
  `451ae274aeeb0c820b247fcc0223c8db78c8716273a34f04ee41abffefb600e8`.
  Resym/perf_ioctl runtime behavior remains untested.

## MTK_BLOCK_TAG provider milestone

- Restored the stock block-tag provider tree from the last state before the
  blocktag revert series (`cea476ff7aa2`): `blocktag-core.c`,
  `blocktag-index.c`, the blocktag header, MMC `mtk_mmc_block` hooks, UFS
  `ufs-mtk-block` hooks and the stock block/MMC/UFS/ext4/FUSE/writeback
  instrumentation points.
- `CONFIG_MTK_BLOCK_TAG=y` and `CONFIG_MMC_BLOCK_IO_LOG=y` resolve from the
  X663 defconfig. The `rs_index_init`/`rsi_*` symbol cluster and
  `perf_ioctl` index hooks are now present, along with 45 of 51 stock
  `mtk_btag_*` functions. The six stock legacy procfs helpers
  (`mtk_btag_pipe_*` and `mtk_btag_percent_*`) are not present in the
  available history and remain an explicitly tracked gap; no substitute was
  invented.
- The earaio worker is compiled outside the `SCHED_TUNE` guard while the
  top-app schedtune detection stays guarded, because the candidate currently
  has UClamp active and `SCHED_TUNE` disabled; no scheduler policy or config
  was changed.
- Full `Image.gz modules` build passes (`logs/x663-blocktag-build.log`).
  Config gaps fell to 189 absent / 79 non-`n` absent; vendor ABI totals remain
  529 exact CRCs, 382 different CRCs and 0 missing exports. `Image.gz` SHA-256:
  `ec46aade1b1748741e0bf888c2d797a5b6032d837809374d8f949f0696492700`.
  Block-tag and storage instrumentation runtime behavior remains untested.

## MTK_PERF_COMMON and MTK_PERF_TRACKER provider milestone

- Restored the real `drivers/misc/mediatek/perf_common` provider:
  `perf_common.c`, `perf_tracker.c`, `perf_tracker.h`,
  `perf_tracker_internal.h`, `perf_tracker_trace.h`, its Kconfig and
  Makefile, the scheduler-tick `perf_common()` hook, and the MIDGARD
  `perf_update_gpu_counter()` call site/include path.
- `CONFIG_MTK_PERF_COMMON=y`, `CONFIG_MTK_PERF_TRACKER=y` and
  `CONFIG_MTK_CORE_CTL=n` resolve as stock. `perf_common`, `perf_tracker`,
  `perf_tracker_enable`, `hit_long_check` and the three `perf_index` trace
  events are present in the candidate image.
- Full `Image.gz modules` build passes (`logs/x663-perf-tracker-build.log`).
  Config gaps fell to 188 absent / 78 non-`n` absent; vendor ABI totals remain
  529 exact CRCs, 382 different CRCs and 0 missing exports. `Image.gz` SHA-256:
  `3b3b6f197ba730d800221524c3a6768b0b786ce37f99c9b47602ad1b3c3c9df7`.
  Perf tracker and GPU counter runtime behavior remains untested.

## MTK_FPSGO_V3, MTK_TASK_TURBO and scheduler/UClamp milestone

- Restored the stock-era FPSGO/task-turbo provider slice from
  `e58f5b532c6d^` and the cleanup reversals: `performance/boost_ctrl`
  (`cpu_ctrl`, `eas_ctrl`, `uclamp_ctrl`, `topo_ctrl`, `boostctrl_main`),
  `eara_thermal` MT6768/MT6779 platform files, FPSGO/FBT CPU boost trees and
  headers, and the scheduler-extension/task-turbo hooks. Replaced
  `cpu_ctrl.c` and `cpu_ctrl.h` with the stock-era `c465e83f6493^` versions and
  kept the stock `sched_unisolate_cpu` declaration/call; the `eas_plus.h`
  include guard and `kernel/sched/stubs.c` bounds-checked isolation wrappers
  were restored from the same snapshot.
- Reconciled UClamp with the newer ACK static-key fast path while restoring the
  stock two-argument `uclamp_update_active_tasks(css, clamps)` and
  `uclamp_update_active(p, clamp_id)` API, `uclamp_se_set`,
  `uclamp_st_restrict`, `uclamp_update_root_st`, `init_root_st_uclamp`,
  `uclamp_none`, `uclamp_bucket_id` and `for_each_clamp_id`. The root schedtune
  sysctl path now builds and `CONFIG_SCHED_TUNE=y` coexists with
  `CONFIG_UCLAMP_TASK=y` and `CONFIG_UCLAMP_TASK_GROUP=y` as stock.
- Restored the task-turbo scheduler/binder/futex/rwsem/cgroup/proc hooks. Reverted
  the cgroup-ID kernfs backport `5291d674af23` to the stock `struct cgroup.id`
  layout (stock `bpf_get_current_cgroup_id` loads `cgroup.id` at `[x8,#104]`),
  fixed the BPF callers and the no-`CONFIG_CGROUPS` stub, and made the blocktag
  schedtune path compile with `SCHED_TUNE` enabled.
- Rebuilt from a clean output directory with Android Clang 11.0.1 and
  `LLVM=1`. The resolved configuration reports `CONFIG_CC_IS_CLANG=y`,
  `CONFIG_LD_IS_LLD=y`, `CONFIG_AS_IS_LLVM=y`, `CONFIG_TOOLS_SUPPORT_RELR=y`,
  `CONFIG_COMPAT_VDSO=y` and `CONFIG_RELR=y`, matching the stock compiler/linker
  feature set. Full `Image.gz modules` build passes (`logs/x663-fpsgo-build.log`,
  exit 0; no errors). `Image.gz` SHA-256:
  `9dada936af63349eebd29cc80fb668ae5ccb327b43aa496da9c22e7663a5011c`.
  Config differences (`logs/x663-current-config-differences.*`): 177 absent
  (106 stock-`n`, 71 non-`n`), 6 defined-missing (five stock-`n` plus
  `LZ4HC_COMPRESS`), the same 2 changed exceptions (`JUMP_LABEL`,
  `CRYPTO_ZSTD`) and 86 recomputed symbols.
- Stock-symbol checks: all 94 stock `uclamp`/`schedtune` names and 268/276
  perfmgr/CPU-control/EAS/topo names are present. FPSGO/FBT/task-turbo has
  255/329 stock names present. Remaining stock-only names not found in available
  history: 74 FPSGO/FBT/task-turbo symbols (51 `pnp_fbt_cpu_*`, 18
  `fbt_potential_*`, four `fbt_cpu_set_*` helpers and `fpsgo_gen_unique_key`)
  plus 8 `perfmgr_sched_isolated_proc_*`/`perfmgr_set_sched_*isolation_proc_*`
  symbols; no substitute stubs were invented. `TRAN_PNP_FPSGO_BOOST` remains an
  absent config symbol.
- Vendor ABI totals remain 911 required symbols, 529 exact CRCs, 382 different
  CRCs and 0 missing exports. Preserved `MTK_PERF_COMMON`/`MTK_PERF_TRACKER`,
  the `perf_common()` scheduler hook, `kernel/sched/extension/debug_aee.c`,
  observer/resym/perf_ioctl providers, isolation restore `633aa8f3cac6` and
  post-cleanup fixes. All restored FPSGO/task-turbo/cgroup runtime behavior
  remains untested; hardware validation is still 0%.

## X663 FPSGO potential, PnP and scheduler-isolation recovery milestone

- Recovered the stock-only FPSGO/FBT/PnP/potential symbol set from the stock
  ELF, Ghidra decompilations and disassembly: all 82 names that were missing
  after the previous provider milestone (74 FPSGO/FBT symbols and 8
  scheduler-isolation proc symbols) are now present in the candidate image.
- Reconstructed `fbt_potential_lock`/`fbt_potential_unlock` to return and pass
  `_raw_spin_lock_irqsave` flags, `fbt_potential_init` with its
  `potential_gate == 0` callback-table clear and `potential_init_done` reset,
  and all wrapper callbacks with the stock 18-slot table mapping, gates and
  return semantics (including the `exit_task` `potential_gate` gate and the
  `end_frame_post` slot-7 guard before the unguarded slot-8 call).
- Reconstructed `fbt_potential_add_freq_ceiling(void *param)` as the stock
  `void` path: `cluster_num < 0` early return, `kzalloc(cluster_num * 8)`
  allocation, rescue/second-rescue headroom selection using the stock
  `rescue_second_copp` boolean, `fbt_get_new_base_blc`, per-cluster
  `limit_clus_ceil` `ropp` clamp validation, `update_userlimit_cpu_freq(1,
  cluster_num, pld)`, full 64-bit `buffer_id`, per-cluster trace-mask bit 0
  systrace output, `fre_free_bhr` trace-mask bit 4 output and `kfree`.
- Restored stock PnP forecast-rescue enable/list-get/list-set, `boost_ta` and
  `boost_mode` semantics verified from stock disassembly, including the
  checked/unchecked `%d` parsing, `potential_gate`/`forecast_enable` gates,
  shadow-to-main entry sync, `strncmp(..., "null", 5)`, enabled-`!=1` free
  slot handling, bounded 15-byte name/opp writes, `1 << (val4 - 1)` mask and
  exact trace/return paths. Auditing the remaining PnP getters/setters against
  the stock disassembly is still in progress.
- Restored the stock scheduler-isolation proc entries in `eas_ctrl.c`
  (`set_sched_isolation`, `set_sched_deisolation`, `sched_isolated`) and the
  stock task lookup/refcount behavior of `fpsgo_gen_unique_key`, and replaced
  the invented FBT trace-mask global with the existing shared
  `fpsgo_systrace_mask`.
- Full `Image.gz modules` build passes (`logs/x663-fpsgo-potential-build.log`,
  exit 0, no compiler errors or warnings outside pre-existing modpost/accdet
  messages). `Image.gz` SHA-256:
  `ddf3e0f9a5b1e884294aece4578cf2e38b3e4911239ad144476f5356a2c76fe4`.
  Vendor-module ABI totals remain 911 required symbols, 529 exact CRCs, 382
  different CRCs and 0 missing exports
  (`logs/x663-fpsgo-potential-module-abi.log`).
- Remaining stock PnP sysfs wrapper/`pnp_ioctl` interception, the stock FRE/FSTB
  PnP interfaces and exact `tran_fre.ko` import/export resolution are still
  unresolved. All recovered FPSGO/PnP behavior remains compile/structural only;
  hardware validation is still 0%.

## X663 PnP FBT getter/setter audit milestone

- Audited all 51 stock `pnp_fbt_cpu_*` functions against the stock ELF
  disassembly. Corrected 23 PnP FBT setters to preserve stock unchecked
  `sscanf("%d")` parsing, unsigned or signed bounds checks, mutex scope and
  exact return values (`count` on success, `-EINVAL` on invalid input, `0`
  for `boost_ta`/`ultra_rescue` early paths where stock returns zero).
- Verified the remaining three PnP setters (`forecast_resuce_en`,
  `forecast_resuce_list`, `boost_mode`) and all 25 PnP getters against stock
  disassembly, including lock ordering, `%d` versus `%d\n` formats, raw
  spinlock flags, forecast table direction and list finalization semantics.
- Full incremental `LLVM=1` build passes (`logs/x663-pnp-audit-build.log`,
  exit 0, no new compiler warnings). `Image.gz` SHA-256:
  `2074bf7a38865ec0f4ebc4618967c05b085d7dddc897f295eb8d73bad71160d0`.
  Vendor-module ABI totals remain 911 required symbols, 529 exact CRCs, 382
  different CRCs and 0 missing exports
  (`logs/x663-pnp-audit-module-abi.log`).
- Next recovery target remains the stock PnP sysfs wrapper layer and
  `pnp_ioctl` interception, followed by FRE/FSTB PnP interfaces and
  `tran_fre.ko` import/export resolution. All PnP behavior remains
  compile/structural only; hardware validation is still 0%.

## X663 PnP manager (pnpmgr) implementation milestone

- Implemented the stock Transsion PnP manager in
  `drivers/misc/mediatek/performance/fpsgo_v3_topology/pnpmgr/pnpmgr.c`
  (`pnpmgr_init`, `pnp_ioctl`, sysfs groups for `pnpmgr`, `ams`, `fpsgo`,
  `fstb` and `fbt`) and wired it into `fpsgo_v3_topology/Makefile`.
- Added real Kconfig symbols `CONFIG_TRAN_PNPMGR` (bool, depends on
  `MTK_FPSGO_V3 && MACH_MT6768`), `CONFIG_TRAN_PNP_FPSGO_BOOST` and
  `CONFIG_TRAN_PNP_GAME_CTL` (both depend on `TRAN_PNPMGR`). The stock
  `x663_defconfig` selections now resolve; `TRAN_PNP_FPSGO_BOOST` is no longer
  an absent config symbol.
- Preserved stock strings, defaults, sysfs attributes, ioctl handling, ring
  bookkeeping, error messages and `late_initcall(pnpmgr_init)` ordering from
  the stock ELF evidence. No invented register, table or firmware values were
  added; `pnpmgr.o` compiles cleanly with the candidate configuration.
- All PnP behavior remains compile/structural only; hardware validation is
  still 0%.


## X663 FRE framework implementation milestone (2026-12-30)

- Implemented the stock kernel-side FRE helper layer in
  `drivers/misc/mediatek/performance/fpsgo_v3_topology/fre/fre.c`, wired
  through `fre/Makefile` and `fpsgo_v3_topology/Makefile`. It provides the 17
  stock helpers `fre_work_create`, `fre_irq_work_create`, `fre_work_stop`,
  `fre_irq_work_queue`, `fre_kthread_queue_work`, `fre_idr_preload`,
  `fre_idr_preload_end`, `fre_idr_alloc`, `fre_idr_replace`, `fre_idr_remove`,
  `fre_idr_find`, `fre_idr_match_ids`, `fre_get_time`,
  `fre_put_task_struct`, `fre_get_task_struct`,
  `fre_get_task_struct_by_vpid` and `fre_get_task_uid`, all exported with
  non-GPL `EXPORT_SYMBOL`.
- Added the real `CONFIG_TRAN_FRE` symbol (`bool`, depends on
  `MTK_FPSGO_V3 && MACH_MT6768`), resolving the existing `CONFIG_TRAN_FRE=y`
  selection in `x663_defconfig`.
- Restored stock FBT/PnP globals and exports in `fbt/src/fbt_cpu.c`:
  `atomic_t g_tran_pnp_forecast_resuce_en`, `g_fre_ml_test_mask` and
  `g_fre_init_ready`; `fre_potential_ops[18]`, `fre_work_fn` and
  `fre_irq_work_fn`; exported `fbt_free_bhr`, the PnP lock/unlock and
  potential wrappers and `fbt_potential_add_freq_ceiling`. Removed the
  premature `potential_gate = 1` initialization so `fre_init` controls
  `g_fre_init_ready`. Exported `fpsgo_systrace_mask` and
  `__fpsgo_systrace_c` from `base/src/fpsgo_base.c`.
- All 25 FRE/PnP symbols imported by stock `tran_fre.ko` are exported from the
  candidate `vmlinux` with non-GPL `EXPORT_SYMBOL` (the stock module is
  Proprietary). The CRC comparison has 11 exact matches, 14 different CRCs
  and 0 missing exports (`logs/x663-fre-abi-verify.log`); the mismatches and
  their header/config/declaration causes are documented in
  `MODULE_ABI_REPORT.md`.
- Full `Image.gz modules` build passes (`logs/x663-fre-build.log`, exit 0,
  only pre-existing modpost/accdet warnings). `Image.gz` SHA-256:
  `058f8870f40bc0c925c28cbc9d54d90e1852e7ed12804db07bba964aa0972f98`.
  All FRE/PnP behavior remains compile/structural only; hardware validation is
  still 0%.

## X663 blocktag pipe/percent/klog restoration milestone (2026-12-30)

- Restored the stock `struct mtk_blocktag` blocktag interface layout by adding
  `dentry.dlog_pipe`, `dentry.dlog_percent` and `wl_count[100]`; the resulting
  layout matches the stock offsets (`wl_count` at 4440, `list` at 5240, struct
  size 5256).
- Implemented the per-device `blockio_pipe` and `blockio_percent` proc entries
  created by `mtk_btag_alloc`: `mtk_btag_pipe_open/read/poll/release` follow
  the stock O_NONBLOCK, waitqueue, global pipe-count and copy-length/return
  behavior, while `mtk_btag_percent_open/show` use `single_open` and print all
  100 workload histogram buckets with the stock `percent %d, %lld\n` format.
- Rewrote `mtk_btag_klog` to match the stock behavior: no `klog_enable` gate,
  workload-percent histogram increment, `%s.q:%d.` prefix, `wl` fields before
  `rt`/`wt`, plain `{%d:%d:%d:%d:%d}` pidlog entries, trailing `.\n`, pipe
  count update and `wake_up_interruptible`. The pipe and percent helpers are
  static, matching the local symbols in stock `vmlinux`.
- All 51 stock `mtk_btag_*` symbols are now present in the candidate, along with
  all `rs_index_init`/`rsi_*`/`perf_rsi_*` symbols. Full `Image.gz modules`
  build passes (`logs/x663-blocktag-pipe-build.log`, exit 0, with only the
  pre-existing modpost section-mismatch notice and accdet double-export
  warnings). `Image.gz` SHA-256:
  `02d457b0a7fa2279aa431aae1b932344a36dd11f25c9fc69f5ebcfac9742d929`.
  Blocktag runtime behavior remains untested on hardware.


## X663 tranlog/cloudengine and resource-monitor provider restoration milestone (2026-12-30)

- Restored the stock 19-slot `g_tranlog_operation` and 8-slot
  `g_cloudengine_operation` global operation tables and all matching kernel
  wrappers under `drivers/misc/mediatek/trancare/` using the shared
  `mt-plat/tranlog.h` header. The wrapper null-default returns, format-buffer
  sizes, mutex behavior, load-state tracking (`notify_load_ko` /
  `get_load_ko_state`), `trancare_init` global clear behavior and the literal
  `"&g_mutex"` lock name match the decoded stock vmlinux.
- Restored the stock resource-monitor provider in `resmonitor.c`: exported
  `rlk_monitor_parent` created by `proc_mkdir("resource_monitor", NULL)`, the
  seven `res_*` wrappers, and exported `get_batteryId()` returning cached
  `gm.battery_id` from `mtk_battery_core.c`. Restored the stock I/O-manager
  procfs provider in `iomanager.c` (`/proc/iomanager/activity` with the exact
  128-byte buffer, write/show/open semantics and error format).
- Refactored `tran_saletool.c` to use the shared `g_tranlog_operation`
  wrappers instead of its duplicate local struct/global/wrappers. Added the
  stock `page_writeback` module parameters (`vm_dirty_ratio`,
  `dirty_background_ratio`, `set_pid`, mode 0644) and the stock
  `current->pid == set_pid` override in `domain_dirty_limits` (ratios 204 and
  40).
- Added real Kconfig symbols `TRAN_TRANLOG`, `TRAN_IOMANAGER_SUPPORT` and
  `TRAN_RM_SOLUTION` under `drivers/misc/mediatek/trancare/Kconfig` and wired
  them in the MTK Misc menu/Makefile. Regenerating `x663_defconfig` with the
  Android Clang environment changes only those three symbols to `=y`.
- Full `Image.gz modules` build passes (`logs/x663-trancare-build.log`, exit 0,
  only pre-existing modpost section-mismatch notice and accdet double-export
  warnings). `Image.gz` SHA-256:
  `e7eda3c05e39f7d3ee133770f6966be5104382c370f222a22481c84ee6788f39`.
- ABI verification (`logs/x663-trancare-module-abi.log`): `trancare.ko` has 64
  required imports with 42 exact CRCs, 22 different and 0 missing;
  `resmonitor.ko` has 61 required, 37 exact, 24 different and 0 missing;
  `tran_fre.ko` remains 51/30/21/0. Across all 19 stock modules the totals are
  1447 required, 830 exact, 556 different and 61 missing; 14 modules now have
  zero missing imports. Remaining missing imports are `app_defrag.ko` (3),
  `memfusion.ko` (39), `tran_gc_ko.ko` (9), `mm_defrag_ko.ko` (8) and
  `f2fs_compress_ko.ko` (2); see `MODULE_ABI_REPORT.md`.
- New provider exports have 5 exact CRCs (`notify_load_ko`,
  `cloudengine_getConfig`, `rlk_monitor_parent`, `res_get_batteryId`,
  `res_nsec_to_clock_t`) and 11 documented mismatches from struct/prototype
  drift (tranlog/cloudengine tables and content getters, resmonitor
  task-struct wrappers, and the shared `msg_*`/`is_tid_enable` wrappers). No
  fake declarations or CRC overrides were used. Direct loading of stock modules
  remains blocked by the 4.19.191 vs 4.19.325 vermagic difference, and hardware
  runtime validation remains 0%.


## X663 f2fs defrag/compress provider restoration milestone (2026-12-30)

- Added the shared `drivers/misc/mediatek/include/mt-plat/f2fs_tran.h` header
  and `drivers/misc/mediatek/trancare/f2fs_tran.c` provider, wired into
  `trancare/Makefile` under the existing `CONFIG_F2FS_FS=y` (`obj-$(CONFIG_F2FS_FS)
  += f2fs_tran.o`) with no Kconfig delta.
- Restored the stock operation tables and wrappers: the 7-slot
  `struct f2fs_compress_operation` (`0x38` bytes), the 3-slot
  `struct app_defrag_operation` (`0x18` bytes) and the 9-slot
  `struct fs_defrag_operation` (`0x48` bytes, six active callbacks plus three
  reserved pointers). All 16 provider exports use `EXPORT_SYMBOL`: the three
  global tables, all seven `f2fs_compress_operation_*` wrappers, all three
  `app_defrag_*` wrappers, `fs_defrag_handle`, and the newly exported
  `f2fs_defragment_range` and `f2fs_commit_super` helpers. The other
  `fs_defrag_*` wrappers are internal and unexported, matching the stock
  `ksymtab` set.
- Preserved the stock null callbacks and argument masking: status/ioctl
  wrappers return `-1`, bool/count wrappers return `0`/`false`, void wrappers
  are no-ops, `is_compress_whitelist` returns `int`, and bool arguments are
  masked to bit 0.
- Full `Image.gz modules` build passes (`logs/x663-f2fs-tran-build.log`, exit 0,
  only the pre-existing modpost section-mismatch notice and accdet double-export
  warnings). `Image.gz` SHA-256:
  `69fcfb391989451310c78577ed2a516574b14207cbe9d766464d78f79983b89e`.
- ABI verification (`logs/x663-f2fs-tran-module-abi.log`): `app_defrag.ko` has
  39 required imports with 16 exact CRCs, 23 different and 0 missing (was
  39/16/20/3); `f2fs_compress_ko.ko` has 23 required with 13 exact, 10 different
  and 0 missing (was 23/13/8/2). All 19 stock modules total 1447 required, 830
  exact, 561 different and 56 missing exports; 16 modules now have zero missing
  imports. Remaining missing imports are `memfusion.ko` (39), `tran_gc_ko.ko`
  (9) and `mm_defrag_ko.ko` (8).
- The five newly satisfied stock imports (`f2fs_defragment_range`,
  `f2fs_commit_super`, `g_app_defrag_operation`, `g_fs_defrag_operation`,
  `g_f2fs_compress_operation`) all have different CRCs from struct/prototype
  drift between stock 4.19.191 and candidate 4.19.325; no fake declarations or
  CRC overrides were used. Direct loading of stock modules remains blocked by
  the vermagic difference, and hardware runtime validation remains 0%.

## X663 tran_gc provider restoration milestone (2026-12-30)

- Restored the stock `tran_gc` provider in
  `drivers/misc/mediatek/trancare/tran_gc.c` with shared header
  `drivers/misc/mediatek/include/mt-plat/tran_gc.h`, wired unconditionally via
  `obj-y += tran_gc.o`. The 0x40-byte `struct tran_gc_operation` layout matches
  stock offsets: lifetime type a/b at bytes 0/1, product name at bytes 2..9,
  callback pointer at +0x20, and reserved regions through +0x3f. Exported
  `g_tran_gc_operation`, `g_tran_gc_flag[4]`, `fb_on_atomic`, `tran_charge_nf`,
  `dev_get_max_lifetime`, `dev_get_fb_on`, `tran_get_charger_type`,
  `tran_app_wakelock_status`, `f2fs_gc`, `f2fs_balance_fs_bg` and `__iget`
  with `EXPORT_SYMBOL`.
- Restored stock behavior: `device_initcall(init_tran_gc)` logs
  `tran_gc init`, clears +2..+0x19 and +0x28..+0x3f, installs
  `app_defrag_get_defrag_status` at +0x20 and sets `g_tran_gc_flag` to
  `{1,0,1,1}`; `dev_get_max_lifetime` returns the unsigned maximum of the two
  lifetime bytes; `dev_get_fb_on` returns `fb_on_atomic`; the MMC rev>=7
  ext_csd decode writes the lifetime bytes and copies `card->cid.prod_name`
  into `g_tran_gc_operation`; `mtk_charger_probe` publishes `&info->evt_nh`
  through `tran_charge_nf`; `tran_get_charger_type` matches the stock
  online/chg_type logging path; `tran_app_wakelock_status` counts active
  wakeup sources under `wakeup_srcu` and logs
  `tran_show_wakelocks ret is %d`.
- Full `Image.gz modules` build passes (`logs/x663-tran-gc-build.log`, exit 0,
  only the pre-existing modpost section-mismatch notice and accdet double-export
  warnings). `Image.gz` SHA-256:
  `71f8e217d2e354398d622cf857aad814cc230b9ca5000e8fd151604ede5cbcf8`.
- ABI verification (`logs/x663-tran-gc-module-abi.log`): `tran_gc_ko.ko` has 68
  required imports with 38 exact CRCs, 30 different and 0 missing (was
  68/36/23/9). All 19 stock modules total 1447 required, 832 exact, 568
  different and 47 missing exports; 17 modules now have zero missing imports.
  Remaining missing imports are `memfusion.ko` (39) and `mm_defrag_ko.ko` (8).
  The two newly satisfied exact CRCs are `tran_get_charger_type` and
  `tran_app_wakelock_status`; the other seven newly satisfied imports differ
  from candidate 4.19.325 declaration/struct drift and are documented in
  `MODULE_ABI_REPORT.md`. `dev_get_max_lifetime` and `dev_get_fb_on` are also
  exported as in the stock `ksymtab` but are not imported by any stock module.
  No fake declarations or CRC overrides were used; stock module loading remains
  blocked by the vermagic difference, and hardware runtime validation remains
  0%.


## X663 reverse-buddy / mm_defrag provider restoration milestone (2026-12-31)

- Restored the stock reverse-buddy allocator and compaction provider surface
  used by `mm_defrag_ko.ko`: `include/linux/gfp.h` adds `___GFP_NO_REVERSE`
  bit 25, `__GFP_NO_REVERSE` and raises `__GFP_BITS_SHIFT` from 25 to 26;
  `include/linux/mmzone.h` adds `reverse_free_list[MIGRATE_TYPES]` and
  `nr_free_reverse` to `struct free_area` (candidate layout 208 bytes, stock
  208 bytes); `mm/internal.h` adds `ALLOC_REVERSE` (`0x100`), the five-slot
  `struct tran_mm_defrag_operation` and helper/wrapper declarations.
- Restored stock reverse-buddy marker and free-list behavior: the marker is
  stored in `page->index` as constant `6`, buddy order uses `page->private`,
  `PageBuddy` uses `page->page_type` with mask `0xf0000080 == 0xf0000000`,
  and the allocator fastpath selects `ALLOC_REVERSE` unless `__GFP_NO_REVERSE`
  is set while `gfp_to_alloc_flags` preserves the `0x100 & ~(gfp_mask >> 17)`
  slowpath rule. `__zone_watermark_ok` checks reverse lists alongside normal
  lists and, under `ALLOC_REVERSE`, checks order-1 `nr_free_reverse` plus the
  reverse PCP-type/CMA lists. The slowpath reserve-flag path re-applies
  `ALLOC_REVERSE & ~(gfp_mask >> 17)` after `reserve_flags`, matching the stock
  `__alloc_pages_nodemask` disassembly.
- Restored the allocation, free, fallback, migration, isolation and
  `done_merging` hooks, the five-slot `tran_mm_defrag_operation` global, and
  the exported helper/wrapper set (`tran_set_pcppage_migratetype`,
  `tran_rmv_page_order`, `tran_page_is_buddy`, `tran_find_suitable_fallback`,
  `tran_reset_cached_positions`, `tran_compact_scanners_met`,
  `tran_is_via_compact_memory` and `tran_mm_defrag_operation`), all with
  `EXPORT_SYMBOL`. The `compact_control` offsets match stock (free_pfn 72,
  migrate_pfn 80, order 100, mode 116, direct_compaction 123, whole_zone 124,
  contended 125, finishing_block 126) and the `compact_zone` loop maps
  `COMPACT_NO_SUITABLE_PAGE` to `COMPACT_CONTINUE` after tracing the original
  callback result.
- Added the four real Kconfig symbols used by the stock configuration:
  `CONFIG_REVERSE_BUDDY` (`mm/Kconfig`) plus `CONFIG_F2FS_TRAN_GC`,
  `CONFIG_TRAN_F2FS_DEFRAGMENT` and `CONFIG_DEFRAG_GC` (`fs/f2fs/Kconfig`),
  each with a prompt so the existing `x663_defconfig` selections resolve to
  `y`. The regenerated config verifies all four plus `CONFIG_COMPACTION=y`,
  `CONFIG_CMA=y`, `CONFIG_MEMORY_ISOLATION=y` and `CONFIG_F2FS_FS=y`.
- Full `Image.gz modules` build passes (`logs/x663-mm-defrag-reserve-build.log`,
  exit 0, only the pre-existing modpost section-mismatch notice and accdet
  double-export warnings; the new `compaction.h` `struct node` warning was
  removed by a forward declaration). `Image.gz` SHA-256:
  `10afcd3dc9b44499b1d3a092e98b5a19856b6fa54ff3db7bd70b714e65a2d7ec`;
  `vmlinux` SHA-256:
  `acf16b9200e1aeb9e0907b93059d13aa67b93b99570c7ba4f62944613b811ae3`.
- ABI verification (`logs/x663-mm-defrag-module-abi.log`): `mm_defrag_ko.ko`
  has 16 required imports with 6 exact CRCs, 10 different and 0 missing (was
  16/6/2/8). All 19 stock modules total 1447 required, 832 exact, 576
  different and 39 missing exports; 18 modules have zero missing imports,
  leaving only `memfusion.ko` (39). The eight restored exports all differ in
  CRC because their struct/prototype hashes (the operation table, `free_area`
  and compaction helpers) drift between stock 4.19.191 and candidate 4.19.325;
  `module_layout` and `printk` also differ, while the six exact symbols are
  `pfn_valid`, `memstart_addr`, `__stack_chk_guard`, `__stack_chk_fail`,
  `__list_del_entry_valid` and `__list_add_valid`. No fake declarations or
  CRC overrides were used; direct loading remains blocked by the vermagic
  difference and hardware runtime validation remains 0%.
