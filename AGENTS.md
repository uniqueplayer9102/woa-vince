# Vince handoff

## GPU work through GPU39

Read [gpu/AGENTS.md](gpu/AGENTS.md) for the current GPU experiments and [gpu/README.md](gpu/README.md) for their source. GPU37 was the last confirmed handset test. GPU38 and GPU39 were offline research. These use the staged GPU29 WIM. Earlier v25-v27 pairs require their own matching WIM. Check current phone state before any hardware operation.

## Start here

The known working baseline is v26 (implementation commit `b625b5b`). On the owner's 4 GB / 64 GB Xiaomi Redmi 5 Plus, temporary U-Boot EFI loads Windows 10 IoT Enterprise LTSC 2021 ARM64 Setup from staged WinPE media. Single-finger touch works through an EFI runtime service and a Windows mouse helper. Keep v26 available for rollback. The v27 WIM was verified on userdata and Fastboot accepted the paired temporary image. The owner saw the v27 performance panel on hardware. Use a fresh directory for v28.

Read [the main README](README.md), [Windows helper build steps](touch/windows/README.md) and [panel identification notes](docs/touch-hardware.md). Older lab notes describe earlier milestones. The current phone firmware source is the **complete** [v27 patch](outputs/vince-emmc-v27.patch). Standalone copies under touch/firmware do not replace the integrated patch.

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

The panel measures wall time including scheduling delays. It cannot establish end-to-end touch latency, CPU frequency. Eight active processors do not establish sustained throughput. No paired loading times were collected for the eMMC optimization.

### v27 on Vince

The owner reported 632 MiB available out of 1,407 MiB total and slightly smoother input. The timing mode was unspecified. Polling delays were unchanged. Both the normal memory mapping and dram_init in the phone patch specify 0x58000000 bytes (1,408 MiB) starting at 0x20000000. The Windows reading is within 1 MiB of that limit. It does not demonstrate memory pressure.

Before expanding RAM, compare a recovery /proc/iomem capture and early boot reservations with the [saved DT notes](outputs/vince-next.md). Preserve display and firmware reservations and account for bootloader placement. Keep the v27 pair available.

## Next useful experiment

1. Before changing firmware, compare v27 Adaptive and fixed timing using the existing timing button. Record idle and continuous drag separately for at least ten seconds each. Check missed short taps after idle. The helper currently requests 10 ms during contact, 16 ms after release and 30 ms after 64 idle samples. The actual Windows timer cadence matters.
2. Record the available and total MiB, mean and maximum poll intervals and firmware call time from v27. The helper measures start-to-start intervals separately from API call cost. QEMU verified drag and timing selection. Compare measurements on hardware before changing delays.
3. If firmware cost dominates, investigate the two QUP3 reads in `lib/efi_loader/efi_runtime.c`. Keep the interrupt acknowledgement, mapping checks, bounded waits and error handling. Verify any new transaction on this Synaptics panel. QEMU only mocks the samples.
4. Optional later work includes an on-screen keyboard, command prompt launcher and framebuffer measurements. No native Windows HID, multitouch, GPU acceleration or full Windows installation has been demonstrated.

## Build and verify

- Use separate clean U-Boot checkouts at `e50b1e8715011def8aff1588081a2649a2c6cd47` (v2025.10). Follow the README build sequence with the [v27 substitutions](touch/windows/README.md). Apply exactly one phone patch. Stage the helper into a fresh copy of boot index 2, launch the root `X:\setup.exe`, then bind the exact WIM **before** compiling. Launching the sources subdirectory executable left v24 at “Setup is starting”.
- Export future patches against the pinned base. Include new source files with `git add -N` before `git diff`. Check application on a clean base. Keep published files free of Windows media, device identifiers, personal photos, private paths and binary dumps.
- Run `bash tools/test.sh` and compile `touch/rmi/test.c` per the panel notes. The script also runs the host tests for the helper mapping and timing (`touch/windows/test-touchmap.c`, `test-timing.c`), the EFI variable handler (`touch/firmware/test-variable.c`) and the QUP validation paths (`touch/firmware/test-qup.c`). Rebuild the helper and test a staged copy in [QEMU](tools/qemu/README.md). Check that Windows Setup, touch drag and the timing toggle still work. QEMU cannot test SDCC1 or real I²C timing.
- Physical framebuffer is 1080 × 2160 XRGB8888 at 0x90800000, pitch 4320. QEMU uses 0x91000000. Never boot emulator firmware on the phone.

## Phone and recovery

Use temporary Fastboot boot only. Keep the installed boot partition, OrangeFox and the existing userdata layout intact. The tested FAT32 volume is already staged on userdata. The firmware serves a read-only virtual disk from it. Windows PE running in RAM does not imply native eMMC support in Windows.

For an authorized update, confirm device identity, battery and the recovery mount (mmcblk0p50, FAT32). Verify the current WIM against a saved PC copy. Stage the new file in recovery RAM if space permits, verify SHA-256, replace only `/data/sources/boot.wim`, sync and verify again. Check Fastboot product vince and the paired image hash before RAM boot. To recover, use Power + Volume Up for OrangeFox or Power + Volume Down for Fastboot. Restore the previous matching WIM before booting its image. Do not erase, reformat or flash partitions.

Hashes below identify the original tested pairs. Rebuilding or servicing may change them. See [RAM image SHA-256 values](docs/hardware-images.sha256).

| Image | Tested boot.wim SHA-256 |
|---|---|
| v25 | `43100b97ca0d2e7ea8e048d5724106c752c4a72e930d1fc277f1dce96b532935` |
| v26 | `cd1baa2064bf65e98d8eef1acae23f8eb104a3f3d87e4bd6f64d0549bd4e9ca7` |
| v27 | `15f52c4d0b456605c313463097a9cc24964665e5c5a45511bc46a2b61f5225ad` |
