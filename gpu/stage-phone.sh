#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
src=$(realpath -e "$1")
out=$2
mkdir "$out"
cp build/VinceGPU.exe "$src/boot.wim" "$out/"
cd "$out"
printf '%s\r\n' '[LaunchApps]' '%SYSTEMROOT%\System32\cmd.exe, /c start "" /b X:\Windows\System32\VinceTouch.exe' 'X:\Windows\System32\VinceGPU.exe' 'X:\setup.exe' >winpeshl.ini
for file in VinceGPU.exe winpeshl.ini; do echo "add $file /Windows/System32/$file"; done | wimlib-imagex update boot.wim 2 >/dev/null
for file in VinceGPU.exe winpeshl.ini; do wimlib-imagex extract boot.wim 2 "Windows/System32/$file" --to-stdout | cmp - "$file"; done
wimlib-imagex extract boot.wim 2 Windows/System32/VinceTouch.exe --to-stdout | cmp - "$src/VinceTouch.exe"
sha256sum boot.wim
