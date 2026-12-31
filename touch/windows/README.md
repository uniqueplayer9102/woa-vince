# v27 WinPE single-pointer test

The ARM64 helper polls the VinceTouch EFI variable using adjustable timing and sends absolute mouse movement, press and release events through SendInput. It requires SeSystemEnvironmentPrivilege. It provides no HID device or multitouch. The firmware patch includes the runtime QUP3 reader for the tested Synaptics panel.

Start with a clean U-Boot checkout as in the main README. Substitute these steps for the v22 patch command. Use clang-21, lld-link-21 and wimlib-imagex on Linux. Supply the original LTSC 2021 ARM64 Setup WIM with boot index 2. Choose a fresh staging directory.

~~~bash
bash touch/windows/build.sh "$PWD/build/helper"
bash touch/windows/stage.sh /absolute/path/to/original/boot.wim "$PWD/build/helper/VinceTouch.exe" "$PWD/build/pe27"
git -C build/uboot apply "$PWD/outputs/vince-emmc-v27.patch"
python3 touch/windows/bind_wim.py build/uboot build/pe27/boot.wim
~~~

Continue with the defconfig, make and packing steps, naming the output vince-v27.img. Servicing changes WIM metadata. Bind the exact staged copy before compiling. The firmware checks size and two 64 KiB samples. Verify the full SHA-256 separately after transfer. Keep the original WIM for v22. Use temporary Fastboot boot only.

Try opening a dropdown and dragging the Setup window. The rightmost diagnostic bar shows green on release, cyan on press or red on a controller access error. Windows may repaint the strip. In QEMU a simulated press at (540, 867) followed by 47 steps of three pixels downward and release moved the Setup window 141 pixels. On physical v24 the strip tracked presses and releases. On v25 the handset tester confirmed that single-finger input worked in Windows Setup.

## Measuring v27

The panel shows the logical processor count Windows reports as active, aggregate CPU utilization from GetSystemTimes, and available / total physical memory in MiB. The poll interval row reports mean and maximum time between consecutive poll starts. The first interval can span a panel refresh. Switching timing modes discards the previous sample. The second row shows completed touch polls per second, mean elapsed microseconds per firmware API call and total elapsed milliseconds in those calls per second. This includes scheduling delays. CPU frequency and per-core load are not measured.

Tap the timing button to alternate between the v25 delay of 16 ms and adaptive delays of 10 ms during contact, 16 ms after release and 30 ms after 64 consecutive inactive polls. Windows scheduling affects actual rates. Compare ten seconds at rest in each mode and then try rapid taps and a long drag. Fixed timing is available if brief taps get missed. Hide stats leaves a restore button.

The phone patch uses readsl for aligned 512-byte FIFO reads on the little-endian Device-nGnRnE mapping with one barrier after the burst. Unaligned buffers retain the previous code. QEMU uses a RAM disk and cannot establish eMMC performance. Compare the time from the start to the end of Loading files on the same phone. Keep the matching v26 WIM and boot image for rollback.

## Sources and host tests

`bridge.c` contains the freestanding Windows ABI, the poll loop and the panel thread. The coordinate scaling, the active-sample decision and the adaptive delay live in `touchmap.h`, and the poll accounting lives in `timing.h`, so both can be compiled on the host. `tools/test.sh` runs `test-touchmap.c` and `test-timing.c` with `cc -Wall -Wextra -Werror`. Changing a delay or the accepted sample range requires updating those expectations. The helper cannot be rebuilt without clang-21 and lld-link-21.
