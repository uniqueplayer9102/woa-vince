#!/bin/bash
# Emulator only. Never boot this firmware on a phone.
set -euo pipefail
cd "$(dirname "$0")/.."
repo=$(realpath -e "$1")
tree=$(mktemp -d /var/tmp/vgpu29.XXXXXXXX)/qemu
echo "$tree"
git clone -q --no-local "$2" "$tree"
test "$(git -C "$tree" rev-parse HEAD)" = e50b1e8715011def8aff1588081a2649a2c6cd47
git -C "$tree" apply "$repo/tools/qemu/winpe-touch.patch"
python3 gpu29/tables.py "$repo" build/acpi29
cp gpu29/qemu-only.h build/acpi29/mock.h "$tree/lib/efi_loader/"
file="$tree/lib/efi_loader/efi_acpi.c"
grep -q 'printf("EFI RSDP' "$file"
sed -i '/^DECLARE_GLOBAL_DATA_PTR;/a#include "qemu-only.h"
 /printf("EFI RSDP/i\    addr = with_mock(addr);' "$file"
make -s -C "$tree" vince_efi_defconfig
make -s -C "$tree" -j8
echo "Emulator only: $tree/u-boot.bin"
