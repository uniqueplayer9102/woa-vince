# v25 WinPE single-pointer test

The ARM64 helper reads the VinceTouch EFI variable every 16 ms and sends absolute mouse movement, press and release events through SendInput. It requires SeSystemEnvironmentPrivilege. It provides no HID device or multitouch. The firmware patch includes the runtime QUP3 reader for the tested Synaptics panel.

Start with a clean U-Boot checkout as in the main README. Substitute these steps for the v22 patch command. Use clang-21, lld-link-21 and wimlib-imagex on Linux. Supply the original LTSC 2021 ARM64 Setup WIM with boot index 2. Choose a fresh staging directory.

~~~bash
bash touch/windows/build.sh "$PWD/build/helper"
bash touch/windows/stage.sh /absolute/path/to/original/boot.wim "$PWD/build/helper/VinceTouch.exe" "$PWD/build/pe25"
git -C build/uboot apply "$PWD/outputs/vince-emmc-v25.patch"
python3 touch/windows/bind_wim.py build/uboot build/pe25/boot.wim
~~~

Continue with the defconfig, make and packing steps, naming the output vince-v25.img. Servicing changes WIM metadata. Bind the exact staged copy before compiling. The firmware checks size and two 64 KiB samples. Verify the full SHA-256 separately after transfer. Keep the original WIM for v22. Use temporary Fastboot boot only.

Try opening a dropdown and dragging the Setup window. The rightmost diagnostic bar shows green on release, cyan on press or red on a controller access error. Windows may repaint the strip. In QEMU a simulated press at (540, 867) followed by 47 steps of three pixels downward and release moved the Setup window 141 pixels. On physical v24 the strip tracked presses and releases. On v25 the handset tester confirmed that single-finger input worked in Windows Setup.
