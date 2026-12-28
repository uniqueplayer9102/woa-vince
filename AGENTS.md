# Vince handoff

## Start here

The known working baseline is v26 (implementation commit `b625b5b`). On the owner's 4 GB / 64 GB Xiaomi Redmi 5 Plus, temporary U-Boot EFI loads Windows 10 IoT Enterprise LTSC 2021 ARM64 Setup from staged WinPE media. Single-finger touch works through an EFI runtime service and a Windows mouse helper. Keep v26 available for rollback. The next experimental build can use v27.

Read [the main README](README.md), [Windows helper build steps](touch/windows/README.md) and [panel identification notes](docs/touch-hardware.md). Older lab notes describe earlier milestones. The current phone firmware source is the **complete** [v26 patch](outputs/vince-emmc-v26.patch). Standalone copies under touch/firmware do not replace the integrated patch.

## Physical measurements

The owner reported these v26 readings with adaptive timing selected. They are observations during Setup, not a controlled benchmark.

| Metric | Observation |
|---|---|
| Windows active logical processors | 8 |
| Aggregate CPU utilization | 2% in one sample |
| Available physical memory | 635 MiB in one sample |
| Touch polling | 20–50 polls/s |
| Mean elapsed time per firmware API call | 1,500–2,000 µs |
| Time inside firmware API calls | 43 ms/s in one sample |
| Dragging | Slightly sluggish |

The panel measures wall time including scheduling delays. It cannot establish end-to-end touch latency, CPU frequency or total recognized RAM. Eight active processors do not establish sustained throughput. No paired loading times were collected for the eMMC optimization.

## Next useful experiment

1. Before changing firmware, compare v26 Adaptive and v25 fixed using the existing timing button. Record idle and continuous drag separately for at least ten seconds each. Check missed short taps after idle. The helper currently requests 10 ms during contact, 16 ms after release and 30 ms after 64 idle samples. The actual Windows timer cadence matters.
2. In `touch/windows/panel.h`, show `mem.total >> 20` alongside available MiB. In `bridge.c`, measure actual sample intervals and worst gaps with QueryPerformanceCounter. Separate polling delay from firmware cost before tuning. Preserve the fixed option and retest dragging.
3. If firmware cost dominates, investigate the two QUP3 reads in `lib/efi_loader/efi_runtime.c`. Keep the interrupt acknowledgement, mapping checks, bounded waits and error handling. Verify any new transaction on this Synaptics panel. QEMU only mocks the samples.
4. Optional later work includes an on-screen keyboard, command prompt launcher and framebuffer measurements. No native Windows HID, multitouch, GPU acceleration or full Windows installation has been demonstrated.

## Build and verify

- Use separate clean U-Boot checkouts at `e50b1e8715011def8aff1588081a2649a2c6cd47` (v2025.10). Follow the README build sequence with the [v26 substitutions](touch/windows/README.md). Apply exactly one phone patch. Stage the helper into a fresh copy of boot index 2, launch the root `X:\setup.exe`, then bind the exact WIM **before** compiling. Launching the sources subdirectory executable left v24 at “Setup is starting”.
- Export future patches against the pinned base. Include new source files with `git add -N` before `git diff`. Check application on a clean base. Keep published files free of Windows media, device identifiers, personal photos, private paths and binary dumps.
- Run `bash tools/test.sh` and compile `touch/rmi/test.c` per the panel notes. Rebuild the helper and test a staged copy in [QEMU](tools/qemu/README.md). Check that Windows Setup, touch drag and the timing toggle still work. QEMU cannot test SDCC1 or real I²C timing.
- Physical framebuffer is 1080 × 2160 XRGB8888 at 0x90800000, pitch 4320. QEMU uses 0x91000000. Never boot emulator firmware on the phone.

## Phone and recovery

Use temporary Fastboot boot only. Keep the installed boot partition, OrangeFox and the existing userdata layout intact. The tested FAT32 volume is already staged on userdata. The firmware serves a read-only virtual disk from it. Windows PE running in RAM does not imply native eMMC support in Windows.

For an authorized update, confirm device identity, battery and the recovery mount (mmcblk0p50, FAT32). Verify the current WIM against a saved PC copy. Stage the new file in recovery RAM if space permits, verify SHA-256, replace only `/data/sources/boot.wim`, sync and verify again. Check Fastboot product vince and the paired image hash before RAM boot. To recover, use Power + Volume Up for OrangeFox or Power + Volume Down for Fastboot. Restore the previous matching WIM before booting its image. Do not erase, reformat or flash partitions.

Hashes below identify the original tested pairs. Rebuilding or servicing may change them. See [RAM image SHA-256 values](docs/hardware-images.sha256).

| Image | Tested boot.wim SHA-256 |
|---|---|
| v25 | `43100b97ca0d2e7ea8e048d5724106c752c4a72e930d1fc277f1dce96b532935` |
| v26 | `cd1baa2064bf65e98d8eef1acae23f8eb104a3f3d87e4bd6f64d0549bd4e9ca7` |
