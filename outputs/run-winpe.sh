#!/bin/bash
set -euo pipefail
build=$PWD
tools=$(dirname "$(realpath "$0")")
out=${STAGE:?Set STAGE to an absolute staging directory}
tmp=$(mktemp -d /dev/shm/vince.XXXXXX)
cd "$tmp"
trap 'rm -f guest.raw pe640.fat' EXIT
cp "$out/pe640.fat" .
(
 for i in {1..90}; do
   if grep -q 'Windows ExitBootServices accepted' serial.log 2>/dev/null; then break; fi
   sleep 1
 done
 sleep 3
 echo 'info registers'
 echo 'pmemsave 0x91000000 9331200 early.raw'
 sleep 110
 echo 'info registers'
 echo 'stop'
 echo 'pmemsave 0x91000000 9331200 windows.raw'
 echo 'pmemsave 0x40000000 1069547520 guest.raw'
 echo quit
) | timeout 230 qemu-system-aarch64 -machine virt,acpi=on,virtualization=on -cpu cortex-a53 -m 2304 -nodefaults -nic none -display none -serial file:serial.log -monitor stdio -device loader,file="$build/u-boot.bin",addr=0x41000000,cpu-num=0,force-raw=on -device loader,file="$build/mbr.bin",addr=0x9ff00000,force-raw=on -device loader,file=pe640.fat,addr=0xa0000000,force-raw=on > monitor.log
grep 'PC=' monitor.log
grep 'Windows ExitBootServices accepted' serial.log
test "$(stat -c %s guest.raw)" = 1069547520
python3 "$tools/verify-pe.py" guest.raw | tee evidence.txt
cp early.raw windows.raw serial.log monitor.log evidence.txt "$out/"