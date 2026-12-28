from pathlib import Path
from hashlib import sha256
import zipfile,struct,sys,subprocess,gzip
archive=Path('verified.zip') if Path('verified.zip').exists() else Path('xnu.zip')
assert sha256(archive.read_bytes()).hexdigest()=='0c5dd5f2187be32da52d36ab455d22a63b08d0c9967310d968e159864af0eee4'
with zipfile.ZipFile(archive) as z:
    names=[n for n in z.namelist() if Path(n).name=='kernel.development.sweet']
    print(names)
    k,=names
    Path('kernel.development.sweet').write_bytes(z.read(k))
args='debug=0xc serial=3 cpus=8 keepsyms=1 rd=emmcroot0 emmclist=1 emmchold=120 emmcrw=0 emmcwritetest=0 emmcselftest=0 vincelog=0 adreno=0'
out=Path('../outputs/vince-xnu-diag.img')
out.parent.mkdir(exist_ok=True)
p=Path('ios-rebivincek/vince')
subprocess.run([sys.executable,'-I',str(p/'tools/vince_pack.py'),'kernel.development.sweet',str(out),'--cmdline',args],check=True)
b=out.read_bytes()
assert b[:8]==b'ANDROID!'
ks,_,rs,_,_,_,_,page=struct.unpack_from('<8I',b,8)
assert page==2048
dt=(p/'prebuilt/stock-appended.dtb').read_bytes()
assert b[page+ks-len(dt):page+ks]==dt
assert gzip.decompress(b[page:page+ks-len(dt)])==(p/'prebuilt/loader.Image').read_bytes()
offset=page+((ks+page-1)//page)*page
r=b[offset:offset+rs]
assert len(r)==rs and r[:8]==b'SWEETXNU' and r[72:680].split(b'\0')[0]==args.encode()
base,entry,adt,sz,end,phys,mem=struct.unpack_from('<7Q',r,16)
assert adt+sz<=rs and base<=entry<end and phys==0x20000000 and phys+mem==0x80000000
print('Verified boot header, loader, DTB, payload and boot arguments')
