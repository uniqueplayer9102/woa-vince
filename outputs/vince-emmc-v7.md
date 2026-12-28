# Vince eMMC diagnostic v7

This temporary image uses the inherited SDCC1 controller at 0x07824900 with the GCC branch status registers at 0x0184201c and 0x01842018. It assumes LK left the high-capacity eMMC selected with clocks on. It issues CMD17 via PIO and never sends a card write, erase, reset or mode switch. It changes volatile host interrupt and timeout registers. It stops if the required clocks or power are off.

The virtual disk has an in-memory MBR followed at LBA 2048 by 1310720 sectors from mmcblk0p50 starting at physical LBA 27657232. Writes are rejected. This mapping is specific to the verified handset. It exposes only the 640 MiB staged FAT32 volume. It does not start Windows. The diagnostic checks the FAT label and signature, file sizes and SHA-256 of Boot Manager, BCD, boot.sdi and two 64 KiB samples of boot.wim.

Apply vince-emmc-v7.patch to U-Boot e50b1e8715011def8aff1588081a2649a2c6cd47. In WSL source /var/tmp/env-vince and run make vince_efi_defconfig, make -j8 and bash mkprobe. Copy probe.bin to work/probe-emmc-v7.bin and run python outputs/pack-emmc-v7.py from the project directory. The active checkout is /var/tmp/vince-mmc. The prior v6 tree is unchanged.

The QEMU fixture uses ccflags-y += -DVINCE_FIXTURE in board/emulation/qemu-arm/Makefile with pe640.fat loaded at 0xa0000000 and probe.bin at 0x40280000 on virt, Cortex-A53, 2304 MiB. It passed 10663 sector reads. This exercises the block mapping and FAT checks only. Never boot the fixture on hardware. The hardware build stopped as expected on QEMU with an inactive controller.

Fastboot accepted the temporary hardware image with SHA-256 b2e039972fcf4e2ce24d5b30408884fbb63feddfbc43d1db99e52532cb1c0cf7. Physical screen result pending.
