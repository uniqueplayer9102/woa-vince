#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
repo=$(realpath -e "$1")
base=$(realpath -e "$2")
media=$(realpath -e "$3")
dtb=$(realpath -e "$4")
out=$(realpath -m "$5")
script_dir=$PWD
version=${7:-32}
case "$version" in
    32|33|34|35|36|37) snapshot="../gpu$version/snapshot.h" ;;
    *) exit 2 ;;
esac
python3 check_dt.py "${6:?saved live DTB required}"
if [[ $version == 35 ]]; then python3 ../gpu35/check.py "$6"; fi
tree=$(mktemp -d /var/tmp/vince${version}.XXXXXXXX)/tree
echo "$tree"
git clone -q --no-local "$base" "$tree"
test "$(git -C "$tree" rev-parse HEAD)" = e50b1e8715011def8aff1588081a2649a2c6cd47
git -C "$tree" apply --index "$media/gpu29.patch"
board="$tree/board/emulation/qemu-arm"
cp "$snapshot" regions.h smem32.h "$board/"
if [[ $version == 37 ]]; then cp ../gpu36/snapshot.h "$board/history36.h"; fi
if [[ $version == 35 ]]; then cp ../gpu35/regions.h "$board/"; fi
sed -i '/^static int do_vread/i#ifndef VINCE_FIXTURE\n#include "snapshot.h"\n#endif
/VINCE READ PASS/a#ifndef VINCE_FIXTURE\n    gpu'"$version"'_snapshot();\n#endif' "$board/vince-read.c"
test "$(grep -c "gpu${version}_snapshot();" "$board/vince-read.c")" = 1
sed -i '/^static struct mm_region regions.*= {/a#include "regions.h"' "$board/qemu-arm.c"
grep -q '^#include "regions.h"' "$board/qemu-arm.c"
git -C "$tree" add board/emulation/qemu-arm
git -C "$tree" diff --check HEAD
make -s -C "$tree" vince_efi_defconfig
make -s -C "$tree" -j8 >"${tree%/*}/build.log" 2>&1
(cd "$tree" && bash mkprobe)
mkdir "$out"
git -C "$tree" diff HEAD > "$out/gpu${version}.patch"
python3 "$repo/tools/pack.py" "$tree/probe.bin" "$dtb" "$out/vince-gpu${version}.img"
(cd "$out" && sha256sum vince-gpu${version}.img gpu${version}.patch | tee SHA256SUMS)
bash "$script_dir/verify.sh" "$tree" "$media" "$dtb" "$out" "$version"
