"""Read-only heuristic for a Windows ARM64 QEMU pmemsave."""
import argparse
import mmap
import struct
from collections import defaultdict


def hits(data, token):
    pos = data.find(token)
    while pos >= 0:
        yield pos
        pos = data.find(token, pos + 1)


def kernel_ptr(value):
    return value >> 48 == 0xffff and value % 8 == 0


def process_groups(data, base):
    # Dispatcher object type 3 with two virtual wait-list links.
    groups = defaultdict(set)
    names = ("System", "smss.exe", "csrss.exe", "wininit.exe", "winlogon.exe",
             "services.exe", "svchost.exe", "lsass.exe", "winpeshl.exe",
             "wpeinit.exe", "cmd.exe", "setup.exe", "conhost.exe", "dwm.exe",
             "spoolsv.exe", "taskhostw.exe", "fontdrvhost.exe", "sihost.exe")
    for name in names:
        for pos in hits(data, name.encode() + b'\0'):
            if (base + pos) % 8:
                continue
            for off in range(0x180 + ((base + pos) % 16), min(0x980, pos + 1), 16):
                start = pos - off
                if start < 0 or start + 24 > len(data):
                    continue
                if data[start] != 3 or data[start + 1] != 0:
                    continue
                fwd, back = struct.unpack_from('<QQ', data, start + 8)
                if kernel_ptr(fwd) and kernel_ptr(back):
                    groups[off].add((name, start + base))
    return sorted(groups.items(), key=lambda x: len({n for n, _ in x[1]}), reverse=True)


def pid_offset(data, base, offset, entries):
    # Infer UniqueProcessId using PID 4 and adjacent ActiveProcessLinks.
    for rel in range(0x100, offset - 23, 8):
        found = set()
        for name, addr in entries:
            at = addr - base + rel
            if at < 0 or at + 24 > len(data):
                continue
            pid, nxt, prev = struct.unpack_from('<QQQ', data, at)
            if (0 < pid < 2**32 and pid % 4 == 0 and kernel_ptr(nxt)
                    and kernel_ptr(prev) and (pid == 4) == (name == 'System')):
                found.add((name, pid))
        if len(found) == len(entries) and ('System', 4) in found:
            return rel


def kernel_images(data, base):
    for pos in hits(data, b'MZ'):
        if (pos + base) % 4096 or pos + 4096 > len(data):
            continue
        pe = struct.unpack_from('<I', data, pos + 60)[0]
        if not 64 <= pe <= 3800:
            continue
        p = pos + pe
        if data[p:p + 6] != b'PE\0\0\x64\xaa':
            continue
        opt = p + 24
        if opt + 72 > len(data):
            continue
        if data[opt:opt + 2] != b'\x0b\x02':
            continue
        size = struct.unpack_from('<I', data, opt + 56)[0]
        if size < 0x500000 or data[opt + 68:opt + 70] != b'\x01\x00':
            continue
        end = min(pos + size, len(data), pos + 0x3000000)
        for token in (b'ntkrnlmp.pdb\0', b'ntoskrnl.pdb\0', b'ntkrnlarm64.pdb\0'):
            match = data.find(token, pos, end)
            if match >= 0 and data[match-24:match-20] == b'RSDS':
                yield pos + base, size, token[:-1].decode()
                break


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('dump')
    parser.add_argument('--base', type=lambda x: int(x, 0), default=0x40000000)
    args = parser.parse_args()
    with open(args.dump, 'rb') as f, mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ) as data:
        for addr, size, pdb in kernel_images(data, args.base):
            print(f'ARM64 native image candidate at {addr:#x}, size {size:#x}, nearby {pdb}')
        groups = process_groups(data, args.base)
        for offset, entries in groups[:3]:
            if len({n for n, _ in entries}) < 3:
                break
            print(f'Possible process objects, common ImageFileName offset {offset:#x}')
            rel = pid_offset(data, args.base, offset, entries)
            if rel:
                print(f'Inferred PID offset {rel:#x}, adjacent kernel list links present')
            for name, addr in sorted(entries):
                rel_at = addr - args.base + rel if rel else None
                pid = (struct.unpack_from('<Q', data, rel_at)[0]
                       if rel_at is not None and 0 <= rel_at <= len(data) - 8 else None)
                print(f'  {addr:#x}  PID {pid or "?"!s:>5}  {name}')
        if not groups or len({n for n, _ in groups[0][1]}) < 3:
            print('No consistent process cluster detected. Result inconclusive.')
        print('Snapshot evidence alone cannot establish a responsive Windows desktop.')


if __name__ == '__main__':
    main()
