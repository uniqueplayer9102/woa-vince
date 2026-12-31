#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
for f in outputs/test-*.c; do
    echo "$f"
    cc -O2 "$f" -o "$tmp/test"
    "$tmp/test"
done
cp outputs/acpi17/{test.c,vince-acpi.h,check.py} "$tmp/"
(cd "$tmp"; cc test.c -o test; ./test > sample.bin; python3 check.py)
python3 work/test-prepare-winpe.py
for f in touch/rmi/test.c touch/firmware/test-variable.c touch/firmware/test-qup.c touch/windows/test-timing.c touch/windows/test-touchmap.c; do
    echo "$f"
    cc -Wall -Wextra -Werror "$f" -o "$tmp/test"
    "$tmp/test"
done
