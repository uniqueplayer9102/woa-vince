# Vince GPU experiments

For current power diagnostics see [GPU30](gpu30/), [GPU31](gpu31/README.md), [GPU32](gpu32/README.md) and [GPU33](gpu33/README.md). [GPU34](gpu34/README.md) checks the channel flags. [GPU35](gpu35/README.md) attempts a guarded channel handshake. [GPU36](gpu36/README.md) inspects historical requests and replies before any handshake. [GPU37](gpu37/README.md) decodes the nine historical regulator entries. All eight use the GPU29 WinPE media.

[GPU38](gpu38/README.md) compares the vendor and postmarketOS GPU policies and checks the available CX baseline evidence offline. [GPU39](gpu39/README.md) traces the photographed requests to the LK display regulator table.

The first hardware question is whether Windows has enumerated a display-only adapter, a software renderer, or a render-capable device. Run build/VinceGPU.exe manually in ARM64 WinPE to see the WDDM flags in a dismissible dialog. Record the adapter names, flags and any NTSTATUS codes. No installation or reboot is required. These flags alone cannot demonstrate accelerated drawing or identify the GPU conclusively. A separate rendering and readback test would be needed.

The v27 boot index 2 contains dxgkrnl.sys and the BasicDisplay and BasicRender driver packages. Its System32 directory lacks dxgi.dll, d3d11.dll and vulkan-1.dll. The probe uses GDI32 D3DKMT entry points directly. All five direct imports were checked against exports in that WIM. The host test substitutes mock calls. The ARM64 executable ran under QEMU on a separate WinPE copy. It showed Microsoft Basic Display Driver (0x106) and Microsoft Basic Render Driver (0x105), both software with vendor 0x1414 and device 0x008C. The physical GPU28 run on Vince matched both entries, including flags and IDs. Windows exposed no Adreno WDDM adapter. The handset report confirms enumeration only.

The probe queries driver descriptions (65 and 66), then adapter registry strings (8 and 54). It requests physical adapter index zero for device IDs (31). These are Windows IDs, separate from the Qualcomm chip ID. A missing device ID query is reported with its NTSTATUS.

## GPU28 handset finding

The firmware build's lib/efi_loader/vince-acpi.h matches outputs/acpi17/vince-acpi.h byte for byte. Its DSDT declares CPU0 through CPU7 and has no GPU device. The saved Android device tree describes the Adreno 506, but this WinPE boot uses ACPI. The next milestone is to verify GPU resource discovery through Windows Plug and Play while preserving the basic display path. A compatible graphics driver is also needed for acceleration.

## GPU28 test

Run bash qemu-test.sh with a v27 directory containing boot.wim and pe640.fat, the emulator-only U-Boot binary, and the woa-vince directory. This creates a temporary copy in /var/tmp. The probe starts before Setup without the touch helper in the emulator. Convert capture/first.raw with frame.py and Pillow. The test leaves temporary media for inspection.

For the handset, stage-phone.sh takes the touch27 directory and a new absolute output directory. It verifies that the original touch helper is preserved. The launch order is background touch helper, GPU report, then Setup after OK. Use build/gpu28.patch on the pinned phone U-Boot base and rebind any newly serviced WIM with bind_wim.py before compiling. Use temporary Fastboot boot only. Restore the matching v27 WIM before booting the previous image.

| Local GPU28 file | SHA-256 |
|---|---|
| boot.wim | d5d9c663a2e1229689bb6a418c4097e3b71384488e5a5719c4879dc8143887c9 |
| vince-gpu28.img | 212f8efee87b4a718c3fa7a1a10ba88d59fdbf5de75efba18fb4ad11fe684628 |

## Build and test on Linux

Use Clang and LLD 21, host cc, Python 3.10+, fdtget, and optionally wimlib and pefile for the import check. Run from this directory.

~~~sh
bash build.sh
cc -std=c11 -Wall -Wextra -Werror test.c -o build/test && build/test
python3 -B test_pm4.py
python3 profile.py ../live.dtb
PYTHONPATH=build/python python3 check_imports.py /path/to/boot.wim
python3 pm4.py /path/to/raw-command-buffer.bin
~~~

The PM4 inspector expects a single raw little-endian command buffer starting at a packet boundary. It checks type 4 and type 7 header parity and payload lengths, labels common A5xx opcodes and prints up to six payload words. Extract the stream from a capture container first. It does not execute packets, follow indirect buffers or check opcode semantics.

## Hardware and porting notes

The saved device tree reports chip ID 0x05000600, six clocks, two supplies and a distinct graphics SMMU. See profile.json for addresses and power levels. The initial 320 MHz and top 650 MHz entries are configuration values. Clock rates have not been measured.

Linux lists 136 KiB GMEM, a530_pm4.fw, a530_pfp.fw and a506_zap.mdt for this exact chip. The firmware names describe Linux dependencies. No blobs are bundled. Radish uses Freedreno and DRM synchronization. A Windows port would need a compatible kernel interface for memory allocation, GPU address spaces, submissions and fences. The Qualcomm reference driver repository has no obvious MSM8953 platform directory. No compatible Windows driver has been established.

If only basic adapters appear, inspect the firmware ACPI inventory and Windows PnP resources before attempting a driver. Keep the working framebuffer path independent. For the first rendering milestone, compare a small offscreen clear and readback against a CPU reference on a supported backend.

## Sources

- [Linux A5xx catalog](https://github.com/torvalds/linux/blob/master/drivers/gpu/drm/msm/adreno/a5xx_catalog.c)
- [Linux PM4 packet headers](https://github.com/torvalds/linux/blob/v6.12/drivers/gpu/drm/msm/adreno/adreno_gpu.h)
- [Radish queue](https://github.com/uniqueplayer9102/turnip-rt/blob/main/src/freedreno/radish/rd_queue.c) and [PM4 definitions](https://github.com/uniqueplayer9102/turnip-rt/blob/main/src/freedreno/registers/adreno/adreno_pm4.xml)
- [Microsoft D3DKMT ABI](https://github.com/microsoft/win32metadata/blob/main/generation/WinSDK/RecompiledIdlHeaders/shared/d3dkmthk.h)
- [WOA Qualcomm reference drivers](https://github.com/WOA-Project/Qualcomm-Reference-Drivers)

## GPU29 ACPI and Plug and Play

GPU29 adds a project-specific ACPI device ID, VNC0506. Windows reads the firmware declaration. The probe does not access GPU registers or enable acceleration. The phone declares MMIO 0x01C00000 through 0x01C3FFFF and IRQ 0x41 (GIC SPI 33 plus 32). The expected missing-driver problem is 0x1C. If Windows has no allocated configuration, the probe displays boot resources when available.

ARM64 WinPE in QEMU detected ACPI\VNC0506\0 with problem 0x1C and allocated configuration result 0xE. The boot configuration reported the synthetic range 0x0E000000 through 0x0E03FFFF and IRQ 0xC8. Both Microsoft software adapters remained visible. QEMU uses different addresses to avoid flash. Never use the emulator image on the handset.

From this directory with the cross toolchain, iasl and WinPE tools on PATH, set repo to the absolute woa-vince path, upstream to a clean U-Boot source at e50b1e8715011def8aff1588081a2649a2c6cd47, and base to the media directory. Use a fresh output directory for every phone build.

```bash
bash build.sh
cc -std=c11 -Wall -Wextra -Werror gpu29/test-pnp.c -o build/test-pnp && build/test-pnp
bash gpu29/qemu-build.sh "$repo" "$upstream"
# Set emulator to the u-boot.bin path printed above.
bash qemu-test.sh "$base/touch27" "$emulator" "$repo"
bash gpu29/phone.sh "$repo" "$upstream" "$base/touch27" "$base/gpu29-new" "$POS/work/ios-rebivincek/vince/prebuilt/stock-appended.dtb"
```

The GPU29 WIM was verified on userdata and Fastboot accepted the paired temporary image. On physical Vince, WinPE enumerated `ACPI\VNC0506\0` with status 0x01802400 and problem 0x1C (no driver). The allocated configuration query returned 0xE. Boot resources matched the phone ACPI table exactly, with MMIO 0x01C00000 through 0x01C3FFFF and IRQ 0x41 (65). Both Microsoft software adapters remained visible. This verifies firmware enumeration only. GPU power, register access, interrupt delivery and rendering remain untested.

Keep gpu28/boot.wim and gpu28/vince-gpu28.img together for rollback. Restore the matching WIM before booting GPU28.
