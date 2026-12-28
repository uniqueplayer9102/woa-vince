"""Update the two sampled WIM checks in a patched v24 U-Boot tree."""
import hashlib
from pathlib import Path
import re
import sys

if len(sys.argv) != 3:
    sys.exit("usage: bind_wim.py UBOOT_DIR BOOT_WIM")
source = Path(sys.argv[1]) / "board/emulation/qemu-arm/vince-read.c"
wim = Path(sys.argv[2])
size = wim.stat().st_size
if not 131072 <= size < 2**32:
    sys.exit("Unexpected WIM size")
code = source.read_text()
pattern = re.compile(r'check_file\("sources/boot\.wim",(\d+),(\d+),65536,\(const u8\[\]\)\{[\d,]+\}\)')
matches = pattern.findall(code)
if len(matches) != 2 or matches != [(matches[0][0], "0"),
                                    (matches[0][0], str(int(matches[0][0]) - 65536))]:
    sys.exit("Unexpected WIM checks. Source unchanged.")

def replace(match):
    offset = 0 if match[2] == "0" else size - 65536
    stream.seek(offset)
    sample = stream.read(65536)
    if len(sample) != 65536:
        sys.exit("Short WIM read")
    digest = ",".join(map(str, hashlib.sha256(sample).digest()))
    return f'check_file("sources/boot.wim",{size},{offset},65536,(const u8[]){{{digest}}})'

with wim.open("rb") as stream:
    updated = pattern.sub(replace, code)
if updated != code:
    source.write_text(updated)
