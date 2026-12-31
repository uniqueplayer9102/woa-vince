#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
flags=(-I. -std=c11 -Wall -Wextra -Werror -pedantic -DRPM32_WITH_RING)
if [[ -n ${ARM64_SYSROOT:-} ]]; then
    root=$(realpath -e "$ARM64_SYSROOT")
    prefix="$root/usr/aarch64-linux-gnu"
    arm=(-O2 -static --sysroot="$root" -isystem "$prefix/include" -B"$prefix/lib/" -L"$prefix/lib")
fi
out=$(mktemp -d)
trap 'rm -f "$out/check" "$out/profile.inc"; rmdir "$out"' EXIT
python3 -B check_dt.py "$1"
python3 -B votes/profile_dt.py "$1" > "$out/profile.inc"
cmp votes/profile.inc "$out/profile.inc"
for file in test.c codec/test.c ring/test.c votes/test.c exchange.c ../gpu33/test.c ../gpu34/test.c ../gpu35/test.c ../gpu36/test.c ../gpu37/test.c ../gpu38/test.c; do
    cc "${flags[@]}" -O1 -fsanitize=address,undefined -fno-sanitize-recover=all "$file" -o "$out/check"
    "$out/check"
    if [[ -n ${ARM64_SYSROOT:-} ]]; then
        aarch64-linux-gnu-gcc "${flags[@]}" "${arm[@]}" "$file" -o "$out/check"
        qemu-aarch64 "$out/check"
    fi
done
