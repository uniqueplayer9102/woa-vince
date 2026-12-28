#!/bin/bash
set -euo pipefail
original=${1:?source boot.wim}
exe=${2:?VinceTouch.exe}
out=${3:?new directory}
mkdir "$out"
cd "$out"
cp "$original" boot.wim
cp "$exe" VinceTouch.exe
printf '%s\r\n' '[LaunchApps]' '%SYSTEMROOT%\System32\cmd.exe, /c start "" /b X:\Windows\System32\VinceTouch.exe' 'X:\sources\setup.exe' >winpeshl.ini
printf '%s\n' 'add VinceTouch.exe /Windows/System32/VinceTouch.exe' 'add winpeshl.ini /Windows/System32/winpeshl.ini' | wimlib-imagex update boot.wim 2
for file in VinceTouch.exe winpeshl.ini; do
	wimlib-imagex extract boot.wim 2 "Windows/System32/$file" --to-stdout | cmp - "$file"
done
sha256sum boot.wim
