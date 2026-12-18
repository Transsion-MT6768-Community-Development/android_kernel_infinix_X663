# X663 hardware and driver ledger

Status date: 2026-12-17. This ledger uses only the fresh stock configuration,
DTS/DTBO, recovered stock ELF/symbols, stock modules, and the candidate MT6768
source. **Class describes source availability, not a completed or boot-tested
port.** `U` means unresolved evidence; no class implies on-device functionality.

Evidence abbreviations: CFG = `extracted/config/stock_defconfig.extracted`;
BASE = `extracted/dts/base_00.dts`; OV = `extracted/dts/dtbo_00.dts`;
SYM = `extracted/symbols/kallsyms.txt`; BIN = `stock_vmlinux.elf` strings;
SRC = candidate source at commit `70cad0c271a0b` plus the generic Kbuild fix.

| Component | Fresh stock evidence | Candidate-source delta | Class / next action |
| --- | --- | --- | --- |
| SoC / platform | CFG `CONFIG_MACH_MT6768=y`; stock 4.19.191 | MT6768 4.19.325 platform source exists; recovered standalone X663 DTB and exact defconfig integrated | Candidate DTS/config verified; X663 drivers/ABI/runtime not validated |
| Main PMIC / fuel gauge | BASE `mt6358-pmic`, `mt6358_gauge`; exact battery node, five 300-cell profiles, four QMax=5000 values and all stock parser properties | Full parser coverage, CAR/NTC/VIR reads, auxADC battery-ID detection, unclamped QMax/PSEUDO, multi-temp overrides and dynamic gauge wake timing integrated | Source/build verified; physical battery ID, NTC, gauge and charging runtime remain untested |
| Display panel | CFG selects `rm692c9_fhdp_dsi_cmd_edo_edo_x663` and `ili7835a_fhdp_dsi_cmd_edo_edo_x663`; both names also occur in BIN and stock LCM list structs | Reconstructed with stock params, init/suspend/resume/backlight/HBM/AOD tables and callbacks; both objects and disp_lcm.o compile | Candidates, stock AOD CMDQ transitions, and shutdown/power GPIO callbacks integrated; stock shutdown dispatcher has no in-kernel caller; display runtime pending |
| DTBO LCM-name discrepancy | OV fragment 1 reports `hx83112b_fhdp_dsi_cmd_auo_rt5081_drv`; BIN instead contains the two configured X663 names | HX83112B variants exist in SRC but are not the configured X663 pair | U metadata only; do not substitute HX83112B or infer the active panel from this string alone |
| Touchscreen | CFG `TOUCHSCREEN_MTK_FOCALTECH_TS=y`, `FT3158_COMMON=y`, directory `focaltech_touch`; stock I2C address `0x38`; 16 exact chip-map records | FT3158 I2C transport, power/reset lifecycle, stock input/FOD/gesture/proc and vendor sysfs integrated; 35 core symbols verified | Core candidate integrated; firmware upgrade/factory test disabled pending exact routines/images; touch runtime untested |
| Main camera | CFG/OV `s5kjn1_mipi_raw`; stock ID `0x38e1`, I2C write `0x20`; all nine register arrays byte-identical to stock | Existing driver and EEPROM compile; ID/name/list registration added | Candidate integrated; register/crop/PDAF/VC/power records verified; runtime validation pending |
| Front camera | CFG/OV `hi1631q_mipi_raw`; SYM `HI1631Q_MIPI_RAW_SensorInit`; stock chip `0x1631`, I2C write `0x40`, RAW_MONO, four-lane MIPI | Reconstructed exact tables, crop records, timing and feature controls; isolated full build passes | Candidate integrated; all six power records byte-verified; runtime validation pending |
| Main2 camera | CFG/OV `gc02m1b_mipi_raw`; SYM `GC02M1B_MIPI_RAW_SensorInit`; stock chip `0x02e0`, reported RAW ID `0x02e1`, I2C write `0x20` | Reconstructed from Merlin GC02M1 structure with stock mode/I2C/custom2 deltas; init and gain tables verified byte-identical; object compiled | Candidate integrated; all eight power records byte-verified; runtime validation pending |
| Main3 camera option 1 | CFG/OV `gc6153_serial_yuv`; SYM `GC6153_SERIAL_YUV_SensorInit`; stock chip ID `0x6153`, I2C write `0x80` | Reconstructed ID path and 125 exact register writes; isolated full build passes | Candidate integrated; runtime validation pending |
| Main3 camera option 2 | CFG/OV `gc6133_serial_yuv`; SYM `GC6133_SERIAL_YUV_SensorInit`; stock chip ID `0x00ba`, I2C write `0x80` | Reconstructed ID path and 98 exact register writes; isolated full build passes | Candidate integrated; runtime validation pending |
| Camera I2C topology | OV has `camera_main@10`, `camera_main_two@10`, `camera_sub@36`, `camera_sub_two@40`, EEPROM `@50/@51`, AF `@0c`, CCU `@11/@12`; stock has five I2C driver instances | Five driver names/compatibles/probes and stock bus assignments integrated; recovered full DTS includes exact OV addresses | Candidate code and DTS verified; runtime integration pending |
| Camera clocks/reset/power | OV fragments name GPIO100/99/111 MCLK, GPIO102/101/112 reset, GPIO98/97/110 PDN; stock power table decoded | Five routing records and five sensor power sequences match stock bytes; stock voltage states and no-MIPI-switch ABI integrated | Candidate tables and recovered pinctrl/DTS verified; runtime validation pending |
| Primary charger | CFG `CHARGER_RT9470D=y`; stock RT9471 v1.0.12 with custom HVDCP20/TC30/LED hooks; OV `rt-swchg@53` | RT9470D/RT9471 v1.0.12 and 44 HVDCP20/TC30 algorithm functions integrated; all 49 ops slots and all 44 direct API-call sequences match stock | DCP/RFC, PE50 states, protocol sysfs, full JEITA and nonstandard-type retry integrated; LCD throttling inactive for X663; hardware runtime unverified |
| Saletool / after-sale analysis | Stock gauge accumulation, fault analysis, five event types and callback-based `g_tranlog_operation` registration | Five functions and pre/post-JEITA current tracking integrated with zero unclassified API mismatches | Source/build verified; physical fault reporting and native `trancare.ko` backend remain unimplemented/untested |
| Transsion battery controls | OV `tran,chg_fun`; 11 stock 0664 attributes, write-only limit-current proc, `otg_ftm` commands and extcon USB-HOST state | Core probe, notifier, pinctrl, capacity/OTG controls and 36 checked functions integrated; attribute/callback records match stock | Source/build/structure verified; physical OTG/capacity behavior and saletool paths untested |
| Battery aging | CFG `TRAN_BATTERY_AGING=y`; OV `tran,chg_aging` modules 0–3 all select 0; stock `tran_Q_diff` is 5000 for each battery ID; exact 4x500 table recovered | Aging driver, five 0664 attributes, four uevents, boot flags, gauge/charger hooks and 16 checked functions integrated; linked table is byte-identical | Source/structure verified; physical aging, gauge state and `tran_ctl_aging_capacity`/saletool paths remain separate or untested |
| Divider charger | CFG `CHARGER_HL7138=y`; stock DTS enables `richtek,hl7138` nodes `@5d`, `@6f`, `@55`; stock v1.0.7 probe/init/settings decompiled | Stock-compatible v1.0.7 driver integrated with corrected initialization, ADC, DP/DM, reset and direct-charging paths; all 19 non-null ops slots match stock | Candidate integrated; active hardware variant and charging runtime remain unverified |
| Flashlight AW36515 | CFG `MTK_FLASHLIGHT_AW36515=y`; BASE/OV nodes; SYM `aw36515_i2c_probe`; merged DTS `strobe_main@63` | Reconstructed with exact stock tables and behavior; object compiled and DT bindings checked | Candidate integrated; runtime validation pending |
| Flashlight OCP81375 | CFG `MTK_FLASHLIGHT_OCP81375=y`; SYM `ocp81375_i2c_probe` | Native driver matches all 17 stock functions, register writes, pinctrl and probe constants | Structurally verified and integrated; runtime validation pending |
| Audio codec | CFG `SND_SOC_MT6768_MT6358=y`, `SND_SOC_MT6358=y`; BASE audio/MT6358 and `mediatek,speaker-codec` | Native MT6358 audio integrated with stock `mtk_spk_update_info` and DAI-link codec binding | Source/build verified; playback, capture and codec runtime pending |
| Transsion external audio control | OV `tran_audio,audio`: main/dual/type GPIO166/151/80; AW normal/speech/receiver pulses 2/2/6 and FS 6/6/3 | Stock AW/FS selection, pulse timing, sound events and four mixer controls integrated; 12 functions have zero functional API-call mismatches | Source/structure verified; GPIO80-selected PA type, playback, loopback and factory paths untested; do not infer amplifier IC from GPIO alone |
| Fingerprint | CFG `TRAN_FP_VENDOR="silead chipone"`, SPI mode, regulator power; OV `tran_fp`, `irq-gpio = <0x07>`, `reset-gpio = <0x06>`, `spi-max-frequency = <0x19bfcc0>`; SYM includes cdfinger functions | Transsion framework and stock probe order integrated with Chipone/Silead raw-SPI detection, proc/FB callbacks and 13 core symbols verified | Candidate integrated; other stock vendors and live sensor/TEE operation remain unverified |
| Stock module set | 19 `.ko` files freshly extracted from `vendor_a:/lib/modules`; stock vermagic `4.19.191-g20c2dd72f5fd-dirty`; CONFIG_MODVERSIONS=y | 12 candidate modules, 7 common names; 12 stock modules have no candidate counterpart | ABI blocked: common stock modules need 911 symbols, with 524 exact CRCs, 382 different CRCs and 5 missing exports; 77 stock-named LL/SC atomics and four FM/WMT helpers restored; see `MODULE_ABI_REPORT.md` |

## Verified structural values and warnings

- Boot DTB and DTBO each contain one FDT. Their table metadata is in
  `extracted/dts/base_table.json` and `dtbo_table.json`.
- HL7138 node addresses above are hexadecimal DTS values, not decimal GPIOs or
  proof of physical presence. The full regulator/IRQ properties remain in BASE.
- DTBO pinmux cells are preserved verbatim in the decompiled overlay. They must
  be decoded with the matching MT6768 pinctrl binding before being rewritten.
- `debugfs` could not chown extracted modules as an unprivileged user; extraction
  completed, all expected files have stock sizes and SHA-256 hashes.
- No register table or MIPI command sequence has been ported yet.
