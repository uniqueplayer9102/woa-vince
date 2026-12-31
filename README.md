# Windows on ARM for Xiaomi Redmi 5 Plus (vince)

Experimental ARM64 U-Boot EFI port for the Snapdragon 625 (MSM8953). Developed on a 4 GB / 64 GB handset by uniqueplayer9102.

**v27 boots Windows 10 ARM64 PE on the Redmi 5 Plus with single-touch input and eight active logical processors reported by Windows.** The [WinPE helper](touch/windows/README.md) turns one finger into mouse input in Setup. Dragging feels slightly sluggish. Multitouch, USB input and native Windows access to internal storage remain unverified. This is a temporary firmware boot into Windows PE. No full Windows installation was performed.

GPU research through GPU39 is in [gpu/](gpu/README.md). Hardware has confirmed ACPI enumeration, an RPM channel handshake and historical regulator messages. Windows still uses software rendering. See the [GPU handoff](gpu/AGENTS.md) for current state and source traces.

Start with the [handoff and test results](AGENTS.md) for current builds, emulator tests, rollback and the next performance investigation.

## Hardware results

| Build | Observation |
|---|---|
| v1?v5 | ARM64 EFI, graphics diagnostics, RAM FAT and memory tests. v4 passed on the handset. |
| v6 | Microsoft ARM64 Boot Manager ran from RAM. The intentionally incomplete media produced 0xc000000f. |
| v7?v15 | Restored the inherited SDCC1 host, woke the sleeping card, switched to 19.2 MHz and used DDR sampling. Read-only FAT checks passed on v15. |
| v16 | Windows showed Loading files and then 0xc0000225. |
| v17?v18 | Minimal ACPI with eight CPUs, GICv2 and timers. Reached the final ExitBootServices return path. |
| v19 | RGB0 switched from packed BGR to 1080 ? 2160 XRGB8888 at 0x90800000, 4320 bytes per row. |
| v20 | The diagnostic itself stalled in QEMU on a physical framebuffer write. Avoid this build. |
| v21 | Translation checks and a virtual framebuffer address let the runtime markers progress through magenta. |
| v22 | Added a linear GOP memory device path. The boot logo and spinner were followed by the Windows Setup language dialog on the handset. |
| v23 | Single-finger drawing worked in U-Boot on the Synaptics panel. |
| v24 | [WinPE pointer bridge](touch/windows/README.md) polled a simulated release in QEMU. On the handset the diagnostic strip tracked presses and releases while Setup displayed its startup message. |
| v25 | Starting `X:\setup.exe` restored the language dialog in QEMU. Single-finger input worked in Windows Setup on the handset. |
| v27 | Adds total RAM and mean/max polling gaps with unchanged touch delays. QEMU tested drag and timing selection. Vince reported 632 MiB available out of 1,407 MiB total. |
| v26 | Booted on Vince with aligned eMMC FIFO reads and the [performance panel](touch/windows/README.md). Windows reported 8 active CPUs, 2% busy and 635 MiB available in one sample. QEMU verified dragging and switching modes. |

On v22 the first four positions are unchanged. Magenta in position five indicates GetVariable, yellow in six indicates GetTime and red in seven indicates ResetSystem. Windows can repaint the whole screen.

The v21 bars from left to right mean white for accepted exit, amber for SetVirtualAddressMap, cyan for an available translated strip, green for relocation and magenta for a later runtime call. A red third bar indicates a missing mapping. A red sixth bar indicates ResetSystem. A missing bar alone cannot establish a hang.

See the [hardware log](outputs/vince-hardware.md), [memory reservations](outputs/vince-next.md) and [original image hashes](docs/hardware-images.sha256). The older notes record the state at each milestone and refer to the original local workspace.

## Build v22

Use Linux or WSL with Git, GNU Make, AArch64 GCC and binutils, host GCC, bison, flex, OpenSSL development headers, device-tree-compiler, Python 3 and the usual U-Boot build dependencies. Run from the repository root. Each outputs/*.patch is a complete alternative against the pinned upstream revision. Apply only one to a clean tree.

~~~bash
export CROSS_COMPILE=aarch64-linux-gnu-
mkdir -p build
git clone --depth 1 --branch v2025.10 https://github.com/u-boot/u-boot.git build/uboot
test "$(git -C build/uboot rev-parse HEAD)" = e50b1e8715011def8aff1588081a2649a2c6cd47 || exit 1
git -C build/uboot apply "$PWD/outputs/vince-emmc-v22.patch"
make -C build/uboot vince_efi_defconfig
make -C build/uboot -j8
(cd build/uboot && bash mkprobe)
python3 tools/pack.py build/uboot/probe.bin /path/to/stock-appended.dtb build/vince-v22.img
~~~

Supply the [Vince stock DTB](https://github.com/rebopawl-official/ios-rebivincek/blob/208510810f6a7f17fa2686403b513e19fa008f63/vince/prebuilt/stock-appended.dtb) separately. The packer checks SHA-256 and refuses to overwrite a file. Build timestamps and compressor versions can change image hashes. The archived outputs/pack-* scripts used a local reference image. The new packer requires no XNU binary.

**RAM boot only.** Never flash these firmware builds. The port assumes an unlocked Vince with the tested memory map, panel and partition layout. No charging management or interactive recovery is provided in this firmware. Hold Power and Volume Down for Fastboot. No installation or partition-writing script is included.

The hardware test requires a separately staged 640 MiB FAT32 volume at userdata LBA 27657232 on the tested handset. Preparing that partition destroys existing data. The firmware exposes only 1,310,720 sectors through a read-only virtual disk. Verify the layout independently. Do not use the emulator memory addresses on a phone.

## Tests and media

- Run `bash tools/test.sh` for C fixtures, relocated ACPI checksums and positive and negative synthetic UDF tests. Expected invalid-media errors precede the final success message. Fixtures model selected paths, not the complete SoC.
- [Stage your own licensed Windows ARM64 media](outputs/winpe.md) with outputs/prepare-winpe.py. The recorded hashes describe the specific LTSC 2021 test media. Set STAGE to the absolute directory containing media/ and pe640.fat. Run `bash tools/check-fat.sh` to compare key files. For recovery checks use adb on PATH and set ANDROID_SERIAL to the target.
- [QEMU instructions](outputs/winpe-qemu.md) use outputs/winpe-qemu.patch in a separate checkout. Copy outputs/mbr.bin into that tree. Optionally apply tools/qemu/runtime-v22.patch **after** the QEMU patch and before compiling. The alternative v20 overlay reproduces the diagnostic fault. The synthetic 512-byte MBR describes the virtual FAT partition. See [emulator process evidence](outputs/setup-evidence.txt).
- [Earlier XNU experiment](work/pack.py) preserves the local packaging and validation procedure. It depends on separately supplied files from ios-rebivincek and an external kernel archive. It is independent of the Windows port.

## References

- [U-Boot v2025.10](https://github.com/u-boot/u-boot/tree/v2025.10) and its [GPLv2 text](COPYING). Retain upstream licenses and individual file notices.
- [postmarketOS MSM8953 kernel sources](https://github.com/msm8953-mainline/linux/tree/v6.11.1-r0) for Vince hardware and SDHCI, [lk2nd](https://github.com/msm8916-mainline/lk2nd) for bootloader handoff and [Linux MDP5 registers](https://github.com/torvalds/linux/blob/master/drivers/gpu/drm/msm/registers/display/mdp5.xml) for scanout.

Windows installation files, external firmware binaries, device dumps, personal photos and toolchains are excluded. This repository contains the port as source patches, utilities, diagnostic fixtures and lab notes.
