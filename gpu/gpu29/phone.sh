#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
repo=$(realpath -e "$1")
upstream=$(realpath -e "$2")
src=$(realpath -e "$3")
out=$(realpath -m "$4")
dtb=$(realpath -e "$5")
tree=$(mktemp -d /var/tmp/gpu29-phone.XXXXXXXX)/tree
echo "$tree"
git clone -q --no-local "$upstream" "$tree"
test "$(git -C "$tree" rev-parse HEAD)" = e50b1e8715011def8aff1588081a2649a2c6cd47
sed 's/Vince v27/Vince GPU29/g' "$repo/outputs/vince-emmc-v27.patch" | git -C "$tree" apply --index
python3 gpu29/tables.py "$repo" build/acpi29
cp build/acpi29/vince-acpi.h "$tree/lib/efi_loader/"
bash stage-phone.sh "$src" "$out"
python3 "$repo/touch/windows/bind_wim.py" "$tree" "$out/boot.wim"
git -C "$tree" diff --check HEAD
git -C "$tree" diff HEAD > "$out/gpu29.patch"
make -s -C "$tree" vince_efi_defconfig
make -s -C "$tree" -j8 > "$out/build.log" 2>&1
(cd "$tree" && bash mkprobe)
python3 "$repo/tools/pack.py" "$tree/probe.bin" "$dtb" "$out/vince-gpu29.img"
(cd "$out" && sha256sum boot.wim vince-gpu29.img VinceGPU.exe | tee SHA256SUMS)
