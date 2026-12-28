"""Pack probe-winphone.bin using the previously verified Vince Android v0 header."""
from pathlib import Path
import gzip, hashlib, struct
base=Path(__file__).resolve().parent
p=(base.parent/'work/probe-winphone.bin').read_bytes()
dt=(base.parent/'work/ios-rebivincek/vince/prebuilt/stock-appended.dtb').read_bytes()
ref=(base/'vince-xnu-diag.img').read_bytes()
assert hashlib.sha256(ref).hexdigest()=='267668a2a337d2588fbb2c812c71694f2ef641bfadc78d9dbd16f588bb79f82b'
assert ref[2048:2048+struct.unpack_from('<I',ref,8)[0]].endswith(dt)
assert p[56:60]==b'ARM\x64' and struct.unpack_from('<Q',p,16)[0]==len(p)
k=gzip.compress(p,9,mtime=0)+dt
r=bytes(2048)
h=bytearray(ref[:2048])
struct.pack_into('<I',h,8,len(k))
struct.pack_into('<I',h,16,len(r))
h[576:596]=hashlib.sha1(b''.join(b+struct.pack('<I',len(b)) for b in (k,r,b''))).digest()
img=h+k+bytes(-len(k)%2048)+r
assert gzip.decompress(img[2048:2048+len(k)-len(dt)])==p
out=base/'vince-winphone-v6.img'
out.write_bytes(img)
print(len(img),hashlib.sha256(out.read_bytes()).hexdigest())
