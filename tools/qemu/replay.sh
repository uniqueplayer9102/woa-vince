#!/bin/bash
set -euo pipefail
firmware=$(realpath -e "${1:?QEMU U-Boot binary}")
disk=$(realpath -e "${2:?640 MiB FAT image}")
mbr=$(realpath -e "$(dirname "$0")/../../outputs/mbr.bin")
test "$(stat -c %s "$disk")" = 671088640
test "$(stat -c %s "$mbr")" = 512
mkdir "${3:?new capture directory}"
cd "$3"
(
    sleep 65
    echo 'pmemsave 0x91000000 9331200 first.raw'
    sleep 70
    echo 'pmemsave 0x91000000 9331200 last.raw'
    sleep 1
    echo quit
) | timeout 180 qemu-system-aarch64 \
    -machine virt,acpi=on,virtualization=on -cpu cortex-a53 -m 2304 \
    -nodefaults -nic none -display none -serial file:serial.log -monitor stdio \
    -device loader,file="$firmware",addr=0x41000000,cpu-num=0,force-raw=on \
    -device loader,file="$mbr",addr=0x9ff00000,force-raw=on \
    -device loader,file="$disk",addr=0xa0000000,force-raw=on >monitor.log
grep 'Windows ExitBootServices accepted' serial.log
for frame in first.raw last.raw; do
    test "$(stat -c %s "$frame")" = 9331200
done
