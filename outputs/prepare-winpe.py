"""Inspect or stage ARM64 Windows PE files without mounting or booting media."""
import argparse
import hashlib
import json
import re
import shutil
import struct
import tempfile
from pathlib import Path

SECTOR = 2048
MIB = 1024**2
REQUIRED = ("efi/boot/bootaa64.efi", "efi/microsoft/boot/bcd",
            "boot/boot.sdi", "sources/boot.wim")


def check(ok, message):
    if not ok:
        raise ValueError(message)


def number(buf, off, size=4):
    check(off+size <= len(buf), "Truncated header")
    return int.from_bytes(buf[off:off+size], "little")


def descriptor(buf, *expected):
    tag = number(buf, 0, 2)
    check(tag in expected and len(buf) >= 16 and
          (sum(buf[:4])+sum(buf[5:16])) % 256 == buf[4],
          f"Unexpected UDF descriptor {tag}, expected {expected}")
    return tag


def clean(name):
    check(re.fullmatch(r"[A-Za-z0-9_+.-]+", name) and
          not name.endswith(".") and not re.fullmatch(
              r"(?i)(con|prn|aux|nul|com[1-9]|lpt[1-9])(\..*)?", name),
          f"Unsafe file name: {name!r}")
    return name.lower()


def wanted(path, directory):
    if directory:
        return (path in ("efi", "efi/microsoft", "efi/boot", "boot", "sources")
                or path.startswith(("efi/microsoft/boot", "boot/fonts", "boot/resources")))
    return (path in REQUIRED or
            path.startswith(("efi/microsoft/boot/", "boot/fonts/", "boot/resources/")))


class UDF:
    """Subset of ECMA-167 for mastered discs with one physical partition."""
    def __init__(self, fp):
        self.fp = fp
        self.limit = fp.seek(0, 2)
        anchor = self.read(256*SECTOR, SECTOR)
        descriptor(anchor, 2)
        length, start = struct.unpack_from("<II", anchor, 16)
        check(0 < length <= MIB, "Invalid volume descriptor sequence")
        pd = lvd = None
        for i in range(0, length, SECTOR):
            block = self.read(start*SECTOR+i, SECTOR)
            tag = number(block, 0, 2)
            if tag == 8:
                break
            if tag == 5:
                pd = block
            if tag == 6:
                lvd = block
        check(pd and lvd, "Missing UDF partition or logical volume")
        descriptor(pd, 5)
        descriptor(lvd, 6)
        check(number(lvd, 212) == SECTOR and number(lvd, 268) == 1
              and lvd[440:442] == bytes([1, 6])
              and number(lvd, 444, 2) == number(pd, 22, 2),
              "Requires a 2048-byte UDF type-1 physical partition")
        self.base = number(pd, 188)*SECTOR
        self.size = number(pd, 192)*SECTOR
        check(self.base+self.size <= self.limit, "Incomplete ISO partition")
        fsd = self.block(number(lvd, 252))
        descriptor(fsd, 256)
        self.root = number(fsd, 404)

    def read(self, offset, n):
        check(0 <= offset <= self.limit-n, "Read outside ISO")
        self.fp.seek(offset)
        data = self.fp.read(n)
        check(len(data) == n, "Short read")
        return data

    def block(self, sector):
        check((sector+1)*SECTOR <= self.size, "Invalid UDF block")
        return self.read(self.base+sector*SECTOR, SECTOR)

    def entry(self, sector, directory):
        b = self.block(sector)
        tag = descriptor(b, 261, 266)
        check(b[27] == (4 if directory else 5), "Unexpected UDF file type")
        length = number(b, 56, 8)
        mode = number(b, 34, 2) & 7
        end = 176 if tag == 261 else 216
        first = end+number(b, end-8)
        last = first+number(b, end-4)
        check(last <= SECTOR and mode in (0, 1, 3), "Unsupported UDF allocation")
        if mode == 3:
            check(length <= last-first, "Truncated inline data")
            return length, [(self.base+sector*SECTOR+first, length)]
        spans = []
        remaining = length
        for pos in range(first, last, 8 if mode == 0 else 16):
            count, lba = struct.unpack_from("<II", b, pos)
            check(count < 1 << 30 and lba*SECTOR+count <= self.size,
                  "Unsupported UDF extent")
            n = min(count, remaining)
            spans.append((self.base+lba*SECTOR, n))
            remaining -= n
        check(remaining == 0, "Missing UDF file extents")
        return length, spans

    def walk(self, sector, prefix=""):
        check(prefix.count("/") < 12, "Directory nesting too deep")
        size, spans = self.entry(sector, True)
        check(size <= 8*MIB, "Oversized directory")
        data = b"".join(self.read(p, n) for p, n in spans)
        pos = 0
        while pos < size:
            fid = data[pos:pos+38]
            if not any(fid):
                pos = (pos//SECTOR+1)*SECTOR
                continue
            descriptor(fid, 257)
            start = pos+38+number(fid, 36, 2)
            raw = data[start:start+fid[19]]
            pos = (start+fid[19]+3) & ~3
            if fid[18] & 12:
                continue
            check(raw and raw[0] in (8, 16), "Invalid UDF name")
            path = prefix+raw[1:].decode("latin1" if raw[0] == 8 else "utf-16be").lower()
            directory = bool(fid[18] & 2)
            if not wanted(path, directory):
                continue
            clean(path[len(prefix):])
            child = number(fid, 24)
            if directory:
                yield from self.walk(child, path+"/")
            else:
                length, spans = self.entry(child, False)
                yield path, length, spans


def folder(root, prefix=""):
    check(prefix.count("/") < 12, "Directory nesting too deep")
    for item in root.iterdir():
        path = prefix+item.name.lower()
        if not wanted(path, item.is_dir()):
            continue
        clean(item.name)
        check(not item.is_symlink() and not getattr(item, "is_junction", lambda: False)(),
              f"Link rejected: {item}")
        if item.is_dir():
            yield from folder(item, path+"/")
        else:
            check(item.is_file(), f"Expected regular file: {item}")
            yield path, item.stat().st_size, item


def chunks(iso, location, limit):
    if iso is None:
        with location.open("rb") as f:
            while limit:
                buf = f.read(min(limit, MIB))
                check(buf, "Unexpected EOF")
                yield buf
                limit -= len(buf)
    else:
        for offset, length in location:
            n = min(length, limit)
            while n:
                size = min(n, MIB)
                yield iso.read(offset, size)
                offset += size
                limit -= size
                n -= size


def validate(path, data, length):
    if path.endswith(".efi"):
        pe = number(data, 60)
        check(data[:2] == b"MZ" and data[pe:pe+4] == b"PE\0\0"
              and number(data, pe+4, 2) == 0xaa64
              and number(data, pe+24, 2) == 0x20b
              and number(data, pe+92, 2) == 10,
              f"Expected an ARM64 PE32+ EFI application: {path}")
    elif path == REQUIRED[1]:
        check(data[:4] == b"regf" and data[4096:4100] == b"hbin",
              "Invalid BCD registry hive")
        for value in ("\\sources\\boot.wim", "\\boot\\boot.sdi"):
            check(value.encode("utf-16le") in data.lower(), f"Missing BCD reference {value}")
    elif path == REQUIRED[2]:
        check(data[:4] == b"$SDI" and length >= 4096, "Invalid SDI header")
    elif path == REQUIRED[3]:
        check(data[:8] == b"MSWIM\0\0\0" and 124 <= number(data, 8) <= length
              and 1 <= number(data, 120) <= number(data, 44)
              and number(data, 40, 2) == number(data, 42, 2) == 1,
              "Expected a bootable single-part WIM")
        for i in (48, 72, 96):
            size = number(data, i, 8) & ((1 << 56)-1)
            check(size and number(data, i+8, 8)+size <= length, "Invalid WIM resource")
        print("WIM boot index", number(data, 120), "of", number(data, 44))


def run(src, dest, iso):
    files = {}
    for name, size, location in (iso.walk(iso.root) if iso else folder(src)):
        check(name not in files and len(files) < 5000, "Duplicate or excessive files")
        files[name] = (size, location)
    for name in REQUIRED:
        check(name in files, f"Missing {name}")
    total = sum(s for s, _ in files.values())
    check(total <= 4*1024*MIB, "Boot set exceeds 4 GiB")
    for name, (size, location) in files.items():
        if name in REQUIRED or name.endswith(".efi"):
            validate(name, b"".join(chunks(iso, location, min(size, 4*MIB))), size)
    print(f"Header checks passed. {len(files)} files, {total/MIB:.1f} MiB before filesystem overhead.")
    if not dest:
        return
    check(not dest.exists(), "Destination must be new")
    dest.parent.mkdir(parents=True, exist_ok=True)
    check(shutil.disk_usage(dest.parent).free >= total+64*MIB, "Insufficient host space")
    with tempfile.TemporaryDirectory(dir=dest.parent) as temp:
        stage = Path(temp)/"stage"
        manifest = {}
        for name, (size, location) in files.items():
            out = stage/"media"/name
            out.parent.mkdir(parents=True, exist_ok=True)
            digest = hashlib.sha256()
            with out.open("xb") as f:
                for block in chunks(iso, location, size):
                    f.write(block)
                    digest.update(block)
            check(out.stat().st_size == size, f"Short copy: {name}")
            manifest[name] = {"bytes": size, "sha256": digest.hexdigest()}
        (stage/"manifest.json").write_text(json.dumps(manifest, indent=2), encoding="utf-8")
        stage.rename(dest)
    print("Staged", dest/"media")


if __name__ == "__main__":
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("source", type=Path)
    ap.add_argument("--out", type=Path, help="New host staging directory. Omit for inspection only.")
    args = ap.parse_args()
    try:
        if args.source.is_dir():
            run(args.source, args.out, None)
        else:
            check(args.source.suffix.lower() == ".iso", "Expected a complete .iso or folder")
            with args.source.open("rb") as f:
                run(args.source, args.out, UDF(f))
    except (ValueError, OSError, IndexError, struct.error) as error:
        ap.error(str(error))
