# Infinix X663 kernel port documentation

This directory tracks the independent X663 MT6768 port from the documented
LineageOS MT6768 snapshot. It does not claim that the kernel is complete,
booted, or hardware-verified.

- `PORTING_PLAN.md`: ordered workflow and verification gates.
- `PORTING_NOTES.md`: dated evidence, commits, build results and limitations.
- `BASELINE_REPORT.md`: unmodified-source stock/native baseline failures and
  successful Lancelot control build.
- `HARDWARE_LEDGER.md`: component evidence and native/variant/missing status.
- `CONFIG_DELTAS.md`: requested versus resolved stock Kconfig differences.

Large firmware images, reconstructed ELF files, Ghidra projects, object files,
logs and decompiler output remain local build artifacts and are not committed.
Every hardware implementation requires its own focused review and test result.
