# Unmodified-source baseline report

## Inputs and toolchain

- Candidate source: `LineageOS/android_kernel_xiaomi_mt6768`, branch
  `lineage-23.2`, commit `70cad0c271a0bba8765730dc3d55542fc38f1e76`.
- Source version: Linux 4.19.325. The branch has Lancelot/Merlin fragments but
  no Selene board fragment at this commit; it is therefore a candidate MT6768
  base, not a verified drop-in Selene release.
- Stock input: fresh `X663-H6915ABCEFGHIO-S-GL-230918V670.7z`, SHA-256
  `411c3c44251856214a369c73420a46d46d6f84a00a80d651dfb53ff591be337b`.
- Stock config: independently extracted from the fresh stock kernel and
  byte-identical to the supplied comparison file, SHA-256
  `6ada2434a396ef82573db87ee6e5e49ddc1ae53b636f5b7d3ade2add4b0b7f1e`.
- Compiler: Android Clang 11.0.1 r383902, build 6443078, LLVM commit
  `b397f81060ce6d701042b782172ed13bee898b79`, matching the stock config and
  source `build.config.mtk.aarch64`.
- Both builds used out-of-tree output and unmodified source. Exit codes and
  complete logs are under `logs/`.

## Baseline A — stock X663 configuration

- Configuration log: `logs/stock-olddefconfig.log`; exit code 0.
- Full build log: `logs/stock-build.log`; exit code 2.
- Kconfig warnings: duplicate USB20 prompt and unmet direct dependency for
  `MTK_CACHE_PARITY_CHECK` because `MTK_SDA=n` while `MACH_MT6768=y` selects it.
- Requested/resolved comparison: 4,535 requested symbols, 4,418 resolved;
  233 requested symbols are not defined in this Kconfig tree, seven defined
  symbols were dropped, 34 values changed, and 123 options were added or
  recomputed. These are configuration deltas, not a claim of 233 missing
  hardware drivers. See `logs/config-differences.tsv` and
  `logs/config-differences.json`.
- First hard build failure:
  `drivers/misc/mediatek/imgsensor/src/common/v1/gc02m1b_mipi_raw/Makefile`
  is absent while the stock camera configuration selects that sensor.
- Result: **failed; no stock-config kernel image was produced. No source was
  changed to hide or bypass this failure.**

## Baseline B — source-native `vendor/mt6768_defconfig`

- Configuration log: `logs/native-defconfig.log`.
- Full build log: `logs/native-build.log`; exit code 2.
- The build progressed through substantial generic and MT6768 code, then failed
  in `drivers/misc/mediatek/flashlight/flashlight-core.o` with:
  `error: macro name must be an identifier` for `#define -DKBUILD_BASENAME`.
- Result: **failed independently of the X663 stock configuration.** The
  flashlight Makefile must be inspected as a source/Kbuild issue, not as an
  X663 hardware table problem.

## Fresh stock extraction results

- Boot image: header v2, page size 2048, board `CY-X663-H6915`, cmdline
  `bootopt=64S3,32N2,64N2 buildvariant=user`.
- Kernel: 10,855,427-byte gzip stream, SHA-256
  `2a9dc96352c99a9462935f0024b53696a3f087320596a412125a41a997be72c5`.
- Kernel version string: `4.19.191-g20c2dd72f5fd-dirty`, built 2023-09-16.
- DTB container: 119,464 bytes; one FDT entry of 119,400 bytes at offset 64.
- DTBO partition: 8,388,608 bytes; DT table size 45,708 bytes; one FDT entry of
  45,644 bytes at offset 64.
- DTS outputs: `extracted/dts/base_00.dts` (4,990 lines) and
  `extracted/dts/dtbo_00.dts` (2,024 lines).
- `vmlinux-to-elf` found 58,625 kallsyms and reconstructed
  `extracted/symbols/stock_vmlinux.elf`; `nm --defined-only` exports 58,624
  lines to `extracted/symbols/kallsyms.txt`. This count difference is retained
  as a tool diagnostic, not silently corrected.

## Next actions

1. Record the verified component inventory and evidence conflicts in
   `HARDWARE_LEDGER.md`.
2. Fix the independent native Kbuild defect separately from X663 driver work.
3. Audit every stock-selected camera directory before adding or reconstructing
   any sensor; use stock symbols and DTS/DTBO to identify the exact required
   implementations.
4. Re-run the stock baseline after each focused change and preserve the new
   first failure. Do not disable stock hardware merely to make the build pass.
