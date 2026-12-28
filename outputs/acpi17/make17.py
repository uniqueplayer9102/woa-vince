from pathlib import Path
from struct import pack_into as put
b=bytearray(4096)
def table(off,sig,length,rev):
 put('<4sIBB6s8sI4sI',b,off,sig,length,rev,0,b'VINCE ',b'MSM8953 ',1,b'VINC',1)
put('<8sB6sBII',b,0,b'RSD PTR ',0,b'VINCE ',2,0,36)
table(64,b'XSDT',60,1)
table(128,b'FACP',276,6)
put('<I',b,128+112,1<<20) # HW reduced
put('<HB',b,128+129,1,2) # PSCI SMC, ACPI 6.2
table(448,b'APIC',708,4)
for i in range(8):
 o=448+44+i*80
 put('<BBHIII',b,o,11,80,0,i,i,1)
 put('<Q',b,o+32,0xb002000)
 put('<Q',b,o+68,((i//4)<<8)|(i%4))
put('<BBHIQIB',b,448+684,12,24,0,0,0xb000000,0,2)
table(1216,b'GTDT',96,2)
for a in (36,80):put('<q',b,1216+a,-1)
for i,v in enumerate([18,19,20,17]):put('<II',b,1216+48+i*8,v,2)
aml=Path('vince.aml').read_bytes()
assert len(aml)<2048 and not sum(aml)%256
b[1344:1344+len(aml)]=aml
Path('template.bin').write_bytes(b[:1344+len(aml)])
