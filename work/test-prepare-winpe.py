import struct, pathlib, subprocess, sys, tempfile, json
P=pathlib.Path
def put(a,i,v,n=4): a[i:i+n]=v.to_bytes(n,"little")
def make(tag, n=2048):
 a=bytearray(n);put(a,0,tag,2);return a
def stamp(a): a[4]=(sum(a[:4])+sum(a[5:16]))%256;return a
pe=bytearray(1024);pe[:2]=b"MZ";put(pe,60,128);pe[128:132]=b"PE\0\0";put(pe,132,0xaa64,2);put(pe,152,0x20b,2);put(pe,220,10,2)
bcd=bytearray(8192);bcd[:4]=b"regf";bcd[4096:4100]=b"hbin";bcd[5000:5000]=r"\sources\boot.wim \boot\boot.sdi".encode("utf-16le")
sdi=b"$SDI"+bytes(4092)
wim=bytearray(4096);wim[:8]=b"MSWIM\0\0\0";put(wim,8,208);put(wim,40,1,2);put(wim,42,1,2);put(wim,44,2);put(wim,120,2)
for i in (48,72,96): put(wim,i,512);put(wim,i+8,512)
tree={"EFI":{"Boot":{"BOOTAA64.EFI":pe},"Microsoft":{"Boot":{"BCD":bcd}}},"boot":{"boot.sdi":sdi},"sources":{"boot.wim":wim,"install.wim":bytes(8)}}
def synth(file):
 d=bytearray(500*2048)
 def place(i,a):d[i*2048:i*2048+len(a)]=a
 anchor=make(2);put(anchor,16,6144);put(anchor,20,257);place(256,stamp(anchor))
 pd=make(5);put(pd,188,300);put(pd,192,200);place(257,stamp(pd))
 lv=make(6);put(lv,212,2048);put(lv,268,1);lv[440:442]=bytes([1,6]);place(258,stamp(lv));place(259,stamp(make(8)))
 fsd=make(256);put(fsd,404,1);place(300,stamp(fsd))
 index=1
 def entry(a):
  nonlocal index
  i=index;index+=1;he=make(261);he[27]=5
  if isinstance(a,dict):
   he[27]=4; data=bytearray()
   for k,v in a.items():
    ref=make(257,38);ref[18]=2 if isinstance(v,dict) else 0;ref[19]=len(k)+1;put(ref,24,entry(v));data+=stamp(ref)+b"\x08"+k.encode();data+=bytes(-len(data)%4)
  else:data=a
  put(he,56,len(data));put(he,172,8);put(he,176,len(data));put(he,180,index)
  place(300+i,stamp(he));place(300+index,data);index+=(len(data)+2047)//2048;return i
 entry(tree);file.write_bytes(d)
with tempfile.TemporaryDirectory(dir="work") as tmp:
 root=P(tmp);img=root/"test.iso";synth(img)
 def run(*args,ok=True):
  t=subprocess.run([sys.executable,"outputs/prepare-winpe.py",*args]);assert (t.returncode==0)==ok
 run(img,"--out",root/"stage");run(root/"stage/media");run(img,"--out",root/"stage",ok=False)
 assert len(json.loads((root/"stage/manifest.json").read_text()))==4
 for f in (root/"stage/media").rglob("*"):
  if f.is_file():
   b=f.read_bytes();f.write_bytes(bytes(len(b)));run(root/"stage/media",ok=False);f.write_bytes(b)
 put(pe,132,0x8664,2);synth(img);run(img,ok=False)
 print("Fixtures passed")
