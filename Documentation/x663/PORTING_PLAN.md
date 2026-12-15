# Infinix Note 11 X663 kernel port — clean-room workflow

Started: 2026-12-15 UTC
Workspace: `/home/ubuntu/x663-kernel-port-clean-20261215`

This is an independent from-scratch port. No source, build output, extracted
firmware, reverse-engineering output, or documentation from earlier VM work is
used. The only inputs are the user-supplied upstream kernel URL and stock
firmware URL recorded under `inputs/`.

## Target and acceptance criteria

- Target: Infinix Note 11 X663, MT6768 / Helio G88, stock Linux 4.19.191.
- Base: Xiaomi Redmi 10 `selene` MT6768 source from the user-supplied
  LineageOS repository, using a verified 4.19 branch and recording its exact
  commit. A branch substitution is not evidence of hardware compatibility.
- Preserve the stock Android vendor/kernel ABI. Do not add KernelSU or root
  patches.
- Every hardware property must be traceable to a fresh stock DTS/DTSI,
  decompiled stock DTB/DTBO, stock configuration, stock symbol/disassembly, or
  an identified stock module. Unknown values remain explicit TODOs.
- A successful compile alone is not a successful port. Build, image-structure,
  DTB/DTBO, ABI/configuration, and on-device boot checks are separate gates.

## Ordered workflow

### Gate 0 — isolated inputs and reproducibility

1. Keep this workspace separate from every previous VM tree.
2. Audit tools and network services in `logs/tool-audit.txt`.
3. Download the selected upstream source and stock firmware anew. Record URLs,
   branch/commit identifiers, byte sizes, and SHA-256 hashes before extraction.
4. Install missing tools into this workspace where practical. Use the compiler
   identified by the stock configuration for the authoritative baseline, or
   document any toolchain difference and its consequences.

### Gate 1 — fresh stock firmware extraction

1. Unpack the downloaded firmware archive without path traversal or overwriting
   input artifacts. Inventory the archive and hash the relevant stock images.
2. Unpack stock `boot.img`; record header version, page size, load offsets,
   command line, kernel, ramdisk, DTB, and DTBO metadata.
3. Extract the stock in-kernel configuration independently with
   `extract-ikconfig`. If unavailable, mark that fact and use a supplied config
   only as a separately identified comparison input.
4. Reconstruct `stock_vmlinux.elf` with `vmlinux-to-elf`; export sorted symbols
   and retain the tool's diagnostics. Do not infer that symbol recovery was
   complete merely because an ELF was produced.
5. Decode the base DTB and every DTBO entry into separate DTS files. Preserve
   binary originals and metadata so phandle/index interpretation is repeatable.
6. Convert sparse `super.img` if required, unpack its logical partitions in this
   workspace, and inventory stock kernel modules and firmware with hashes and
   ELF metadata. Do not mount partitions or modify the host system.

### Gate 2 — unmodified-source baseline (before any source edit)

1. Record a clean `git status` and exact base commit.
2. Copy the freshly extracted stock configuration into a separate out-of-tree
   build directory and run `olddefconfig`. Save both requested and resolved
   configurations plus all diagnostics.
3. Compare requested symbols with the resolved `.config` and the source Kconfig
   tree. Classify symbols as recognized, renamed, unavailable due to
   dependencies, or absent; absence alone does not prove a missing driver.
4. Build the unmodified source with the stock configuration. Save the complete
   log and machine-readable diagnostics. Stop at and classify each compiler,
   linker, missing-header, missing-source, or configuration failure.
5. Also build the source's own `selene_defconfig` when present. This separates
   upstream-source defects from incompatibilities introduced by the X663 stock
   configuration.
6. Only after these logs exist may board/driver changes begin. A later successful
   build must never retroactively be described as the initial baseline.

### Gate 3 — hardware delta and driver ledger

Create `HARDWARE_LEDGER.md` with one row per component and evidence links:
SoC/PMIC, reserved memory, panels, touch, charger/fuel gauge, cameras,
audio/codec/amp, fingerprint, sensors, connectivity, and storage.

Classify each required driver as:

- **A — native match:** present and compatible; DTS/defconfig integration only.
- **B — variant:** driver family exists, but verified hardware tables, GPIOs,
  regulators, addresses, timing, or initialization differ.
- **C — missing:** no usable implementation exists and reconstruction is needed.
- **U — unresolved:** evidence is insufficient; do not promote to A/B/C by name
  similarity alone.

For every B/C item, record exact stock symbols, source references, binary offset
or virtual address, extracted data file, and validation status. No numeric
register tables, GPIOs, voltages, interrupts, or MIPI commands may be guessed.

### Gate 4 — reverse engineering and clean implementation

1. Prefer GhidraMCP only if independently verified operational in this clean
   workflow. Otherwise install Ghidra in this workspace and use headless
   analysis; cross-check results with AArch64 disassembly and raw data dumps.
2. Export probe/init/power/timing functions and referenced tables for each B/C
   item into `extracted/decompiled/` with symbol/address manifests.
3. Cross-check values against fresh DTS and module metadata. Conflicting evidence
   remains unresolved until explained.
4. Reconstruct idiomatic Linux 4.19 C using the closest matching source driver as
   a structural reference. Preserve UAPI structures and MediaTek/Android ABIs.
5. Wire new code through Kconfig/Makefile with focused commits. Never commit
   decompiler output as production driver code without manual reconstruction.

### Gate 5 — integration and verification

1. Add `x663_defconfig` from the verified baseline, not by blindly merging every
   stock option. Document intentional differences and unresolved symbols.
2. Derive board DTS/DTBO from decoded stock artifacts while preserving source
   copyrights and compatible/source references. Compile all changed DTBs/DTBOs.
3. Run clean and incremental builds with the selected toolchain. Treat warnings
   introduced by the port as defects to triage.
4. Verify image layout and hashes, DTB/DTBO entry structure, exported symbol/ABI
   compatibility where measurable, and absence of root patches.
5. Commit successful source states with the user-requested Git identity. Do not
   push, publish releases, or claim boot success without the corresponding
   authorization/evidence. On-device boot and hardware tests are the final gate.

## Current blockers / explicit unknowns

- The supplied repository currently advertises no `lineage-19.1` branch. The
  exact 4.19 baseline branch/commit must be verified before porting.
- Boot tools, symbol recovery, AArch64 binutils, Ghidra, and Clang were absent
  from `PATH` in the clean audit; GhidraMCP did not answer on port 8080.
- No hardware driver is declared ported or verified at this stage.
