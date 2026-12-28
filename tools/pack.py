"""Build a Vince Android boot v0 RAM image without a reference boot image."""
import argparse
import gzip
import hashlib
import struct
from pathlib import Path

parser = argparse.ArgumentParser(description=__doc__)
for arg in ("probe", "dtb", "output"):
    parser.add_argument(arg, type=Path)
args = parser.parse_args()
probe = args.probe.read_bytes()
dtb = args.dtb.read_bytes()
if hashlib.sha256(dtb).hexdigest() != "ab581e033af43104642b3786fbdc07aff11f53ed9880090e85efb2bdbdbad0eb":
    parser.error("Expected the pinned stock-appended.dtb for Vince")
if probe[56:60] != b"ARM\x64" or struct.unpack_from("<Q", probe, 16)[0] != len(probe):
    parser.error("Invalid ARM64 probe")

kernel = gzip.compress(probe, compresslevel=9, mtime=0) + dtb
ramdisk = bytes(2048)
header = bytearray(2048)
struct.pack_into("<8s10I16s", header, 0, b"ANDROID!", len(kernel), 0x80008000,
                 len(ramdisk), 0x81000000, 0, 0x80f00000, 0x80000100,
                 2048, 0, 0x2000019b, b"vince-m3b")
cmdline = b'androidboot.hardware=qcom msm_rtb.filter=0x237 ehci-hcd.park=3 lpm_levels.sleep_disabled=1 androidboot.bootdevice=7824900.sdhci loop.max_part=7 androidboot.init_fatal_reboot_target=recovery printk.devkmsg=on console=ttyMSM0,115200,n8 androidboot.console=ttyMSM0 earlycon=msm_serial_dm,0x78af000 '
header[64:64 + len(cmdline)] = cmdline
# The legacy Android image ID covers the three payloads and their lengths.
header[576:596] = hashlib.sha1(b"".join(
    part + struct.pack("<I", len(part)) for part in (kernel, ramdisk, b"")
)).digest()
image = header + kernel + bytes(-len(kernel) % 2048) + ramdisk
with args.output.open("xb") as out:
    out.write(image)
print(hashlib.sha256(image).hexdigest(), args.output)
