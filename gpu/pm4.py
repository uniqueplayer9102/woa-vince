"""Inspect a raw little-endian A5xx PM4 stream. Never follow GPU addresses."""
import argparse
import struct
from pathlib import Path

OPS = {0x10:'NOP', 0x26:'WAIT_FOR_IDLE', 0x30:'LOAD_STATE4', 0x33:'EXEC_CS',
       0x38:'DRAW_INDX_OFFSET', 0x3d:'MEM_WRITE', 0x3f:'INDIRECT_BUFFER',
       0x43:'SET_DRAW_STATE', 0x46:'EVENT_WRITE'}

def packets(data):
    pos = 0
    while pos < len(data):
        if len(data)-pos < 4:
            raise ValueError(f'{pos:#x}: incomplete header')
        h, = struct.unpack_from('<I', data, pos)
        kind = h >> 28
        if kind == 4:
            count, key, shift = h & 127, (h >> 8) & 0x3ffff, 7
            label = f'REG {key:#x}'
        elif kind == 7:
            count, key, shift = h & 0x3fff, (h >> 16) & 127, 15
            label = 'CP_' + OPS.get(key, f'{key:#x}')
        else:
            raise ValueError(f'{pos:#x}: unsupported header {h:#010x}')
        for field, value, bit in [('count',count,shift), ('register/opcode',key,27 if kind==4 else 23)]:
            if (value.bit_count() + ((h >> bit) & 1)) % 2 != 1:
                raise ValueError(f'{pos:#x}: invalid {field} parity')
        end = pos + 4*(1+count)
        if end > len(data):
            raise ValueError(f'{pos:#x}: expected {count} payload words')
        yield pos, label, struct.unpack_from(f'<{count}I',data,pos+4)
        pos = end

if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('stream', type=Path)
    args = parser.parse_args()
    try:
        for pos, label, words in packets(args.stream.read_bytes()):
            preview = ' '.join(f'{w:08x}' for w in words[:6])
            print(f'{pos:08x}  {label:<23} {len(words):5}  {preview}', '...' if len(words)>6 else '')
    except (ValueError, OSError) as error:
        parser.error(str(error))
