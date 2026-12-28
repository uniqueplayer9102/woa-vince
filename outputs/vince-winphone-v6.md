# Vince v6 hardware result

On the Xiaomi Redmi 5 Plus (vince), Fastboot accepted a temporary boot of vince-winphone-v6.img. The operator observed Windows Boot Manager and status 0xc000000f on the physical screen, matching the QEMU test. This confirms execution of Microsoft's ARM64 EFI boot manager and visible text output. Windows PE and the kernel were not tested on the phone.

Image SHA-256 is 2916D4C661739D181866017DE9DA52778220F9A0D49942E7143FBFFB44B00981. The 4 MiB MBR disk contains a FAT12 partition starting at sector 2048 with BOOTAA64.EFI, BCD, policy, selected fonts and boot resources. It omits boot.sdi and boot.wim. The boot manager was compared byte for byte with the staged ISO file.

To rebuild, apply vince-winphone-v6.patch to U-Boot e50b1e8715011def8aff1588081a2649a2c6cd47. Set MEDIA to the staged media directory, source the cross compiler environment, run make vince_efi_defconfig, make -j8 and bash mkprobe. Copy probe.bin to work/probe-winphone.bin and run python outputs/pack-winphone-v6.py in the project root.

Fastboot reported 0x1fe00000 bytes (510 MiB). The unmodified boot.wim alone exceeds this by 5928674 bytes. Even a smaller WIM needs separate safe RAM placement. See vince-next.md for reserved regions. No phone partitions were flashed.
