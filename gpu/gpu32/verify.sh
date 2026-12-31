#!/bin/bash
# Verify build output without touching the source checkout's index.
set -euo pipefail
tree=$(realpath -e "$1")
media=$(realpath -e "$2")
dtb=$(realpath -e "$3")
out=$(realpath -e "$4")
version=${5:-32}
[[ $version == 32 || $version == 33 || $version == 34 || $version == 35 || $version == 36 || $version == 37 ]] || exit 2
scratch=$(mktemp -d)
trap 'rm -f "$scratch/index" "$scratch/index.lock"; rmdir "$scratch"' EXIT
(cd "$out" && sha256sum -c SHA256SUMS)
cd "$tree"
test "$(git rev-parse HEAD)" = e50b1e8715011def8aff1588081a2649a2c6cd47
git diff HEAD | cmp - "$out/gpu${version}.patch"
export GIT_INDEX_FILE="$scratch/index"
git read-tree HEAD
git apply --cached "$media/gpu29.patch"
acpi=$(git rev-parse :lib/efi_loader/vince-acpi.h)
git read-tree HEAD
git apply --cached "$out/gpu${version}.patch"
test "$(git rev-parse :lib/efi_loader/vince-acpi.h)" = "$acpi"
python3 - "$out/vince-gpu${version}.img" "$dtb" <<'PY'
import hashlib, struct, sys, zlib
from pathlib import Path
image, dtb = (Path(name).read_bytes() for name in sys.argv[1:])
probe = Path('probe.bin').read_bytes()
def check(ok, label):
    if not ok:
        raise SystemExit('Mismatch in ' + label)
check(hashlib.sha256(dtb).hexdigest() == 'ab581e033af43104642b3786fbdc07aff11f53ed9880090e85efb2bdbdbad0eb', 'stock DTB')
size = struct.unpack_from('<I', image, 8)[0]
check(struct.unpack_from('<8s10I16s', image) == (
    b'ANDROID!',size,0x80008000,2048,0x81000000,0,0x80f00000,0x80000100,
    2048,0,0x2000019b,b'vince-m3b'.ljust(16,b'\0')), 'boot header')
kernel = image[2048:2048+size]
stream = zlib.decompressobj(31)
check(stream.decompress(kernel) == probe and stream.eof, 'firmware')
check(stream.unused_data == dtb, 'appended DTB')
check(image[2048+size:] == bytes((-size)%2048+2048), 'padding or ramdisk')
digest = hashlib.sha1()
for part in (kernel,bytes(2048),b''):
    digest.update(part)
    digest.update(struct.pack('<I',len(part)))
check(digest.digest() == image[576:596], 'Android image ID')
print('Patch, ACPI, phone firmware, stock DTB and image layout verified')
PY
