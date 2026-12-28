set -euo pipefail
cd "${STAGE:?Set STAGE}"
python3 - <<'PY'
import struct,os
p=open('pe640.fat','rb').read(512)
assert p[510:]==b'\x55\xaa' and p[82:90]==b'FAT32   '
assert struct.unpack_from('<H',p,11)[0]==512 and struct.unpack_from('<I',p,32)[0]*512==os.stat('pe640.fat').st_size==640*2**20
print('hidden sectors',struct.unpack_from('<I',p,28)[0])
PY
for f in efi/boot/bootaa64.efi efi/microsoft/boot/bcd boot/boot.sdi sources/boot.wim; do mcopy -i pe640.fat "::$f" - | cmp - "media/$f"; echo "$f OK"; done
sha256sum pe640.fat
