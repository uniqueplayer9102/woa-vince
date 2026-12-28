# Vince hardware checks before a temporary Windows boot

The QEMU build is emulator-only. Its MBR at `0x9ff00000` collides with the phone's no-map pstore. A linear display at `0x91000000` would overlap the splash reservation. Its 640 MiB FAT disk at `0xa0000000` overlaps the possible ADSP shared-memory allocation range.

## Evidence from work/live.dtb

Ranges below use an exclusive end.

| Region | Address range |
|---|---|
| DRAM before carveouts | `0x10000000–0x100000000` |
| External firmware, no-map | `0x84a00000–0x86800000` |
| Modem, ADSP and WCNSS firmware, no-map | `0x86c00000–0x8ef00000` |
| Splash | `0x90001000–0x91400000` |
| Pstore, no-map | `0x9ff00000–0xa0000000` |
| Possible ADSP shared allocation | `0xc0100000–0xc8300000` |

Several shared pools use dynamic placement. Check live bootloader allocations and actual load addresses before expanding the EFI map. Keep the physical display in its tested packed BGR888 mode at `0x90001000`, stride 3240.

## Small next test

1. Reuse the v4 working RAM window `0x40000000–0x60000000` and separate 4 MiB disk at `0x60000000`. Put a partition table inside that disk. Print CurrentEL, MPIDR_EL1, CNTFRQ_EL0 and PSCI_VERSION before launching the EFI diagnostic.
2. Check against the DT's PSCI 1.0 via SMC, Cortex-A53 affinities 0–3 and 0x100–0x103, GICv2 distributor at `0x0b000000`, CPU interface at `0x0b002000`, and 19.2 MHz architected timer. Timer interrupt IDs in DT order are 18, 19, 20 and 17. Verify routing before building Vince-specific FADT, MADT and GTDT tables.
3. Check charge in recovery and query `fastboot getvar max-download-size` in Fastboot. No confirmed download limit was found in the saved files. The v4 Android header specifies kernel address `0x80008000` and ramdisk address `0x81000000`. Check both compressed transfer and decompression space. Embedding the 640 MiB disk directly at that kernel address would span reserved memory. Keep the full Windows media off the phone until a separate RAM transport and placement are verified.

This assessment used saved files only. No device commands were issued.
