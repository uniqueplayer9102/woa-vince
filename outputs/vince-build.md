# Vince ARM64 EFI diagnostics

Use these builds only on the 4 GB Xiaomi Redmi 5 Plus (vince). All tests run from RAM. Never flash the diagnostic images. They have no eMMC driver, interactive input or charging management.

| Image | Test | SHA-256 |
|---|---|---|
| vince-gop-v3.img | EFI graphics app built into U-Boot | 39450bf96e37f1d54dfd60a0a10ac120b11ee186dd1d0bf54aac2a1a1a84e17d |
| vince-ram-v4.img | Same app loaded from FAT in RAM | 2f62ce526af3b5d179b22acf282eb6d3b10fcb6d8827dcd4ada48621763e7c02 |

In QEMU both tests showed GOP PASS. The owner confirmed RAM EFI PASS on physical Vince after a temporary v4 boot. U-Boot loaded the diagnostic from EFI/BOOT/BOOTAA64.EFI on the FAT RAM disk and the app returned success. Windows Boot Manager and WinPE remain untested. The physical display's color order still needs visual confirmation.

The missing RNG warning is expected for this diagnostic. Hold Power and Volume Down to return to Fastboot, or Power and Volume Up for OrangeFox.

## Rebuild in the existing WSL workspace

Use a dedicated checkout of U-Boot v2025.10 at e50b1e8715011def8aff1588081a2649a2c6cd47. Each patch is standalone and repurposes the QEMU board. The current WSL checkout already has the v4 patch applied. From the Windows workspace root in WSL run

    export POS=$PWD
    cd /var/tmp/vince-uboot
    source ../env-vince
    make vince_efi_defconfig
    make -j10
    bash mkprobe
    cp probe.bin "$POS/work/"
    python3 "$POS/outputs/pack-ram-v4.py"

The build uses GCC 15 for aarch64, GNU binutils, mtools and the existing verified Android v0 header and stock DTB. Build timestamps affect hashes. The RAM disk is 4 MiB at 0x60000000, separate from 512 MiB of working memory at 0x40000000. The display is a 24-bit BGR splash buffer with PixelBltOnly GOP. Windows compatibility is unknown. The test has no ACPI tables, Windows files or full size WinPE memory map.
