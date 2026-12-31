"""Generate the handset DSDT and an emulator-only SSDT with synthetic resources."""
from pathlib import Path
import sys
import subprocess as sp
import shutil
import struct

src = Path(__file__).resolve().parent
acpi = Path(sys.argv[1]).resolve() / "outputs/acpi17"
out = Path(sys.argv[2]).resolve()
out.mkdir(parents=True, exist_ok=True)
def run(*args):
    sp.run(args, cwd=out, check=True)
def header(data):
    return ''.join('  '+', '.join(f'0x{x:02x}' for x in data[i:i+12])+',\n'
                   for i in range(0,len(data),12))

gpu = (src/'gpu.asl').read_text()
base = (acpi/'vince.asl').read_text()
assert base.rstrip().endswith('    }\n}')
(out/'vince.asl').write_text(base.rstrip()[:-6]+gpu+'    }\n}\n')
run('iasl','vince.asl')
run('python3',acpi/'make17.py')
blob=(out/'template.bin').read_bytes()
old=(acpi/'vince-acpi.h').read_text()
(out/'vince-acpi.h').write_text(old.split('{',1)[0]+'{\n'+header(blob)+old[old.index('};'):])
shutil.copy(acpi/'test.c',out)
run('cc','test.c','-o','verify')
with (out/'sample.bin').open('wb') as f:
    sp.run(['./verify'],cwd=out,check=True,stdout=f)
run('python3',acpi/'check.py')
aml=(out/'DSDT.dat').read_bytes()
assert aml == (out/'vince.aml').read_bytes()
assert aml.count(b'ACPI0007')==8 and aml.count(b'VNC0506')==1
assert struct.pack('<BHBII',0x86,9,1,0x1c00000,0x40000) in aml
assert struct.pack('<BHBBI',0x89,6,1,1,65) in aml
run('iasl','-d','DSDT.dat')
# virt maps flash at the phone address. Use a separate synthetic range and SPI.
mock=gpu.replace('0x01C00000','0x0E000000').replace('{ 65 }','{ 200 }')
(out/'mock.asl').write_text('DefinitionBlock ("","SSDT",2,"VINCE ","VGPUTEST",1)\n{\nScope (\\_SB) {\n'+mock+'}\n}\n')
run('iasl','mock.asl')
(out/'mock.h').write_text('static const u8 mock_ssdt[]={\n'+header((out/'mock.aml').read_bytes())+'};\n')
