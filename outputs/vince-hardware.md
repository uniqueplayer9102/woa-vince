# Vince Windows PE hardware log

- v15 passed the read-only FAT diagnostic on the phone with wake at XO 19.2 MHz and host DDR timing for CMD17. SHA-256 covers Boot Manager, BCD, boot.sdi and the first and last 64 KiB of boot.wim.
- v16 exposed RAM from 0x20000000 through 0x77ffffff. Boot Manager displayed Loading files and then 0xc0000225. WIM completion is unknown.
- v17 adds initial ACPI tables to test the same failure observed in QEMU. Only CPUs, GICv2 and architected timers are described. No peripheral driver support is implied. The ExitBootServices message indicates a request with a valid map key, not kernel execution.

The device data comes from work/live.dtb and msm8953-mainline Linux v6.11.1-r0 msm8953.dtsi. EFI allocates a reclaimable page, relocates the pointers and recalculates checksums. To test the exact packaged header in outputs/acpi17 under Linux, run gcc test.c -o test, then ./test > sample.bin and python3 check.py. Decode the resulting .dat files with iasl -d. The sample base address is for tests only.

- v18 photo IMG_0810 confirms all seven ExitBootServices checkpoints through the return path. RGB0 reported address 90001000, stride 00000ca8, format 0002243f, unpack 00020001 and size 08700438. Kernel execution remains unconfirmed.
- v19 was launched with fastboot boot. RGB0 can switch to XRGB8888 in the reserved splash region when the inherited configuration matches. Expected address 90800000, stride 000010e0, format 000236ff and unpack 03020001. The original mode remains the fallback. Host test-gop19.c passed under ASan and UBSan for both pixel sizes. Hardware result pending.

The v19 hardware result confirmed all four expected values and size 08700438. Linear scanout works.

v20 launched via fastboot boot. EFI reserves one 64 KiB MMIO window at 0x90c00000 inside the active framebuffer for diagnostics. Bars at y=971 from left to right show white on EBS entry after the key check, amber on SetVirtualAddressMap entry, cyan if the strip has a virtual mapping (red in slot 3 if missing), green after relocation, pink for subsequent GetVariable or GetTime, red in slot 6 for virtual ResetSystem. Windows may overwrite the bars. No bar proves kernel startup on its own.

v20 reached line 7 and white only. QEMU with virtualization on reproduced a stall with X01=914004a8 and X02=ffbf00 during the amber write. Discard v20 as a runtime progress test.

v21 checks EL1 write translation against the intended PA for all 16 pages before drawing and switches to the virtual address supplied by the loader when needed. QEMU reached amber, cyan and green by the first sample and pink by the third. The phone build uses 0x90c00000 instead of the emulator address. Fastboot accepted the RAM boot of SHA256 c0ed867cef343904537b13a446dfa8af4ef2e723b83820d06961c061191f3867. Hardware observations pending. A missing bar can also mean no writable mapping or a redraw.

**v21 hardware result** ? The owner saw white, orange, blue, green, then magenta on the physical phone. This confirms a translated framebuffer and a subsequent GetTime or GetVariable call. We cannot tell which one from magenta. Windows kernel startup and Setup on the phone are unconfirmed.

## v22 - Windows PE reaches Setup on Vince

Fastboot accepted the temporary RAM image. The owner reported the Windows logo followed by diagnostic text alongside a spinner on the handset. The EFI diagnostics write to the shared framebuffer and may remain until Windows redraws that region. The firmware now registers a memory device path for the linear GOP handle, matching the working virtual board. The virtual runtime indicators separate GetVariable (magenta, fifth), GetTime (yellow, sixth) and ResetSystem (red, seventh). These changes were tested together, so the specific cause of the new logo has not been isolated.

The spinner eventually gave way to a blue-purple background and the Windows Setup language dialog. A photo of the physical handset clearly shows the three selection fields and Next button. This confirms that Windows PE reached graphical user space on the Snapdragon 625. The elapsed time was not measured. The separate QEMU test reached the same screen.

The bootloader read the PE volume from eMMC. Whether Windows itself can access eMMC or accept touch or USB input remains untested. No full installation was attempted.
