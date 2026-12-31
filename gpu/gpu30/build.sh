#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
repo=$(realpath -e "$1")
base=$(realpath -e "$2")
media=$(realpath -e "$3")
dtb=$(realpath -e "$4")
out=$(realpath -m "$5")
tree=$(mktemp -d /var/tmp/vince30.XXXXXXXX)/tree
echo "$tree"
git clone -q --no-local "$base" "$tree"
test "$(git -C "$tree" rev-parse HEAD)" = e50b1e8715011def8aff1588081a2649a2c6cd47
git -C "$tree" apply --index "$media/gpu29.patch"
board="$tree/board/emulation/qemu-arm"
cp power/gcc30.h snapshot.h "$board/"
sed -i '/^static int do_vread/i#ifndef VINCE_FIXTURE\n#include "snapshot.h"\n#endif
/VINCE READ PASS/a#ifndef VINCE_FIXTURE\n    gpu30_snapshot();\n#endif' "$board/vince-read.c"
test "$(grep -c 'gpu30_snapshot();' "$board/vince-read.c")" = 1
git -C "$tree" add board/emulation/qemu-arm
git -C "$tree" diff --check HEAD
make -s -C "$tree" vince_efi_defconfig
make -s -C "$tree" -j8 >"${tree%/*}/build.log" 2>&1
(cd "$tree" && bash mkprobe)
mkdir "$out"
git -C "$tree" diff HEAD > "$out/gpu30.patch"
python3 "$repo/tools/pack.py" "$tree/probe.bin" "$dtb" "$out/vince-gpu30.img"
(cd "$out" && sha256sum vince-gpu30.img gpu30.patch | tee SHA256SUMS)
