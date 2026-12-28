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
