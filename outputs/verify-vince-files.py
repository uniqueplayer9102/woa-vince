from pathlib import Path
import os,hashlib,json,subprocess
base=Path(__file__).resolve().parent
adb=['adb','-s',os.environ['ANDROID_SERIAL'],'shell']
def read(cmd):
    return subprocess.check_output(adb+[cmd],text=True).strip()
if read('getprop ro.product.device')!='vince' or read('readlink -f /dev/block/bootdevice/by-name/userdata')!='/dev/block/mmcblk0p50' or '/dev/block/mmcblk0p50 /data vfat ' not in read('cat /proc/mounts'):
    raise SystemExit('Expected Vince userdata mounted as FAT at /data')
expected={k.lower():v['sha256'].lower() for k,v in json.loads((base/'winpe-files.json').read_text()).items()}
actual={}
for line in read('cd /data && find efi boot sources -type f -exec sha256sum {} +').splitlines():
    digest,name=line.split(None,1)
    actual[name.lower()]=digest
bad=[k for k in expected.keys()|actual.keys() if expected.get(k)!=actual.get(k)]
if bad: raise SystemExit('Missing, extra or changed files: '+str(bad))
print('SHA-256 verified',len(expected),'Windows files on Vince')
for k in ['sources/boot.wim','boot/boot.sdi','efi/boot/bootaa64.efi','efi/microsoft/boot/bcd']: print(k,actual[k])
