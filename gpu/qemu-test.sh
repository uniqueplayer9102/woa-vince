#!/bin/bash
# Only operate on temporary copies of the WinPE media.
set -euo pipefail
cd "$(dirname "$0")"
src=$(realpath -e "$1")
fw=$(realpath -e "$2")
repo=$(realpath -e "$3")
out=$(mktemp -d /var/tmp/vince-gpu.XXXXXXXX)
echo "$out"
cp build/VinceGPU.exe "$out/"
cd "$out"
cp "$src/boot.wim" .
cp "$src/pe640.fat" .
printf '%s\r\n' '[LaunchApps]' 'X:\Windows\System32\VinceGPU.exe' 'X:\setup.exe' >winpeshl.ini
for file in VinceGPU.exe winpeshl.ini; do echo "add $file /Windows/System32/$file"; done | wimlib-imagex update boot.wim 2 >/dev/null
wimlib-imagex extract boot.wim 2 Windows/System32/VinceGPU.exe --to-stdout | cmp - VinceGPU.exe
mcopy -o -i pe640.fat boot.wim ::/sources/boot.wim
bash "$repo/tools/qemu/replay.sh" "$fw" pe640.fat capture
