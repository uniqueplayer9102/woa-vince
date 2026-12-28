from pathlib import Path
from struct import unpack_from
b=Path('sample.bin').read_bytes()
def pointer(off):return unpack_from('<Q',b,off)[0]-0x70123000
assert not sum(b[:20])%256 and not sum(b[:36])%256
x=pointer(24)
f,m,g=[pointer(x+j) for j in (36,44,52)]
for off,name in zip([x,f,m,g,pointer(f+140)],['XSDT','FACP','APIC','GTDT','DSDT']):
 data=b[off:off+unpack_from('<I',b,off+4)[0]]
 assert data[:4]==name.encode() and not sum(data)%256
 Path(name+'.dat').write_bytes(data)
 print(name,len(data),'OK')
