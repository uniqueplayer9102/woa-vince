# WinPE touch replay

Use a separate **emulator-only** U-Boot checkout. This patch includes the simulated EFI variable service. Do not combine it with the older QEMU patches or a handset patch. It always returns release unless one of the small input patches is added.

From the repo root on Linux or WSL, prepare a licensed [v26 WIM](../../touch/windows/README.md) and a [640 MiB FAT image](../../outputs/winpe-qemu.md) containing the matching WIM. If starting with an existing FAT image, work on a copy and use `mcopy -o -i build/pe640.fat build/pe26/boot.wim ::/sources/boot.wim`. The disk is loaded into guest RAM and no host storage is attached to Windows.

~~~bash
export CROSS_COMPILE=aarch64-linux-gnu-
git clone --depth 1 --branch v2025.10 https://github.com/u-boot/u-boot.git build/qemu
test "$(git -C build/qemu rev-parse HEAD)" = e50b1e8715011def8aff1588081a2649a2c6cd47 || exit 1
git -C build/qemu apply "$PWD/tools/qemu/winpe-touch.patch"
git -C build/qemu apply "$PWD/tools/qemu/drag.patch"
make -C build/qemu vince_efi_defconfig
make -C build/qemu -j8
bash tools/qemu/replay.sh build/qemu/u-boot.bin build/pe640.fat build/drag-test
~~~

The drag test presses at (540, 867) and moves down 141 pixels before release. Check the title bar against a centered Setup window. For a second run, reverse the drag patch with `git -C build/qemu apply -R "$PWD/tools/qemu/drag.patch"`, apply `mode.patch`, rebuild and choose a new capture directory. The mode test taps (540, 2040) at poll 512. The label should change from Adaptive to v25 fixed. These coordinates assume the tested 1080 × 2160 layout.

Inspect the serial log and two 1080 × 2160 BGRX captures. For example, use `magick -size 1080x2160 -depth 8 bgra:last.raw -alpha off last.png` in the capture directory. The default capture times are 65 and 135 seconds from launch. Slow hosts may need longer. The green bar indicates repeated polling. Performance numbers are guest observations only.
