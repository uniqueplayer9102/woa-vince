# GPU handoff through GPU39

The public source now lives in this gpu directory. The parent workspace's
work/vince-gpu directory is the original development copy. Keep local media,
stock/live DTBs, photos, cross-toolchain sysroots and binary images outside
commits. GPU38 and GPU39 run offline and do not have phone images.

## Confirmed hardware

- GPU29 declares ACPI VNC0506 with the GPU MMIO range and interrupt.
  Windows enumerated it with missing-driver Code 28. Software adapters
  remained active.
- GPU30 and GPU31 read graphics domains, clocks and the LDO as off.
- GPU32 through GPU34 identified and sampled the RPM SMD channel.
- GPU35 opened and closed the RPM channel without a payload.
- GPU36 validated three historical active requests and their matching ACKs.
  Every request had 12 extra wire bytes after the declared payload.
- GPU37 decoded enable, microvolts and load. LDOA3 requested 1, 925000, 17.
  LDOA6 requested 1, 1800000, 100. SMPA3 requested 1, 1225000, 19.
  The last confirmed test was GPU37, followed by its normal WinPE path.
  The phone's current state has not been checked since that test.

No accelerated Windows driver, GPU command execution or native Windows
storage driver has been demonstrated. The driver directory is a resource
discovery skeleton.

## Current investigation

GPU38 compares the saved vendor DTB with the postmarketOS MSM8953
v6.11.1-r0 kernel. It tracks hypothetical AP active/sleep enable, level
and floor fields offline. Its completeness and ownership flags are test
inputs, not evidence of actual firmware ownership.

GPU39 matches all nine observed values to LK's display regulator table.
Its README pins source commits and documents the channel close path.
The inspected LK code preserves those shared display supplies and exposes
no SMPA2 vote record. The inherited AP CX active/sleep levels remain unknown.
Do not infer zero from the absence of SMPA2 in the historical FIFO.

Investigate an authoritative AP request record, actual stock source or a
deliberate takeover strategy before deciding the next power transition.
Linux's initial high vote is a takeover policy, not inherited-state evidence.

## Build and validation

Use the root AGENTS.md and gpu32/README.md. U-Boot is pinned to
e50b1e8715011def8aff1588081a2649a2c6cd47. GPU32's shared scripts support
versions 32 through 37. GPU35 has its own writable control mappings.
GPU36 and GPU37 use GPU32 read-only mappings.

The local GPU29 media and phone DTBs remain external prerequisites.
Never use emulator firmware on hardware. Use temporary Fastboot boot and
preserve recovery and all installed partitions. GPU30 through GPU37 reuse
GPU29's WIM unchanged. Consult per-version README hashes for image identity.

From this directory, run gpu32/test.sh with an absolute saved live DTB path.
Set ARM64_SYSROOT to a suitable cross sysroot for the QEMU ARM64 pass.
The eleven suites passed on native sanitizers and ARM64 before publication.
The root tools/test.sh suite also passed. GPU39's report reproduced from
the pinned source archive. Source trace reproduction is documented in its
README. No new physical test was performed for publication.

Git publication was requested by the owner. Later publication still follows
the owner's instructions for that session.
