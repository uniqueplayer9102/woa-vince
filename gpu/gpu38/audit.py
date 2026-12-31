"""Offline comparison only. No device connection, transport, or power writes."""
from pathlib import Path
import hashlib
import re
import subprocess
import sys

here = Path(__file__).resolve().parent
ref = Path(sys.argv[2])
def pinned(name, digest):
    data = (ref / name).read_bytes()
    if hashlib.sha256(data).hexdigest() != digest:
        raise ValueError("Unexpected reference version: " + name)
    return data.decode()

dts = pinned("msm8953.dtsi", "50e10651869a92080f843452efd99f4b5921299d87d9f3e805c95f2e82f31386")
header = pinned("qcom-rpmpd.h", "e053ecdd9c4c5a8698002e4a29a0a1f0c0c0eac7b966a6d5912ea839af7207fa")
levels = dict(re.findall(r"#define\s+(RPM_SMD_LEVEL_\w+)\s+(\d+)", header))
opps = dict(re.findall(r"(rpmpd_opp_\w+):\s+opp\d+\s*\{\s*opp-level = <(RPM_SMD_LEVEL_\w+)>", dts))
table = dts.split("gpu_opp_table: opp-table {")[1].split("gpu_iommu:")[0]
pm = {}
for hz, block in re.findall(r"opp-(\d+) \{([^}]+)\}", table):
    link = re.search(r"required-opps = <&(\w+)>;", block)[1]
    peak, cfg = re.search(r"opp-peak-kBps = <(\d+)>, <(\d+)>;", block).groups()
    if int(hz) in pm or f"opp-hz = /bits/ 64 <{hz}>;" not in block:
        raise ValueError(hz)
    pm[int(hz)] = int(levels[opps[link]]), int(peak), int(cfg)

dtb = sys.argv[1]
policy = subprocess.check_output([sys.executable, str(here.parent/"gpu32/votes/profile_dt.py"), dtb], text=True)
vendor = {}
for row in policy.splitlines():
    if row.startswith("{"):
        hz, _, level, _, _, _, peak = (int(x, 0) for x in re.findall(r"(0x[0-9a-f]+|\d+)u", row))
        vendor[hz] = level, peak
if vendor.keys() != pm.keys() or len(pm) != 8:
    raise ValueError("Frequency sets differ")

tree = subprocess.check_output(["dtc", "-q", "-q", "-I", "dtb", "-O", "dts", dtb], text=True)
nodes = {}
path = []
for line in tree.splitlines():
    line = line.strip()
    if line.endswith(" {"):
        path.append(line[:-2])
        node = "/" + "/".join(path[1:])
        nodes[node] = {}
    elif line == "};":
        path.pop()
    elif " = " in line:
        key, value = line.rstrip(";").split(" = ", 1)
        nodes["/" + "/".join(path[1:])][key] = value
base = "/soc/qcom,rpm-smd/rpm-regulator-smpa2/regulator-s2-"
for suffix, mask in [("level",3), ("level-ao",1), ("floor-level",3)]:
    props = nodes[base+suffix]
    if int(props["qcom,set"].strip("<>"),0) != mask:
        raise ValueError("Unexpected set mask")
    print(f"SMPA2 {suffix} set={mask} direct supply references")
    phandle = props.get("phandle")
    refs = sorted((n,k) for n,props in nodes.items() for k,v in props.items()
                  if k.endswith("-supply") and v == phandle)
    for n,k in refs:
        print(" ", n, k)
    if not refs:
        print("  none")
print("\nVendor / postmarketOS v6.11.1-r0 GPU policy")
print("MHz     CX levels   DDR peak kB/s      pMOS config peak kB/s")
for hz in sorted(pm):
    a,b = vendor[hz]
    c,d,e = pm[hz]
    print(f"{hz/1e6:5.1f}   {a:3}/{c:3}     {b:7}/{d:7}    {e}" + ("  differs" if (a,b)!=(c,d) else ""))
print("\nStatic references only. Current AP active/sleep CX votes remain unknown.")
