"""Verify the provenance of GPU37's historical requests against pinned LK source."""
from pathlib import Path
import hashlib
import re
import sys

COMMIT = "97e15454b9aac5b48ba8bc106db66035c14106c9"
FILES = {
    "target/msm8953/regulator.c": "193c741c2441904bcc0cf16bd0f138c1c6a7a1dcd60e87dc4a2542e8cee627b3",
    "target/msm8953/target_display.c": "35e19352e22f86bc131fd702875c169ffcd5c5553fc550b1993adaaa9dd4fb02",
    "target/msm8953/init.c": "5260f7bfe87420a529172feb9a39c21ea10a022e5e0f8c90f701fe15e4ea6176",
    "platform/msm_shared/rpm-smd.c": "83b358aa24f24767ba655e10e9aefd953282cdada182b5a11935c85529d33e70",
    "platform/msm_shared/smd.c": "17826247b8e1a7323f09ae0128c6ebc9b692abaecbd17a39c2e0cfd1593b35bf",
}
def read_sources(root):
    sources = {}
    for name, digest in FILES.items():
        data = (root/name).read_bytes()
        if hashlib.sha256(data).hexdigest() != digest:
            raise ValueError("Pinned source mismatch in " + name)
        sources[name] = data.decode()
    return sources

def trace(root):
    sources = read_sources(root)
    regs = sources["target/msm8953/regulator.c"]
    arrays = {}
    for name, body in re.findall(r"static uint32_t (\w+)\[\]\[11\]\s*=\s*\{(.*?)\n\};", regs, re.S):
        enabled = re.search(r"\{\s*(\w+),\s*(\d+),\s*KEY_SOFTWARE_ENABLE,\s*4,\s*GENERIC_ENABLE,\s*KEY_MICRO_VOLT,\s*4,\s*(\d+),\s*KEY_CURRENT,\s*4,\s*(\d+),\s*\}", body)
        if enabled:
            kind, instance, uv, ma = enabled.groups()
            arrays[name] = (kind, int(instance), int(uv), int(ma))
    expected = [
        ("ldo3", "LDOA_RES_TYPE", 3, 925000, 17),
        ("ldo6", "LDOA_RES_TYPE", 6, 1800000, 100),
        ("smps3", "SMPS_RES_TYPE", 3, 1225000, 19),
    ]
    enable = regs.split("void regulator_enable(")[1].split("void regulator_disable(")[0]
    calls = re.findall(r"rpm_send_data\(&([a-z0-9]+)\[GENERIC_ENABLE\]\[0\], 36, RPM_REQUEST_TYPE\)", enable)
    filtered = [name for name in calls if name != "ldo17"]
    if filtered != [r[0] for r in expected]:
        raise ValueError("Display request order changed")
    print("LK reference commit " + COMMIT)
    print("ID  Array  Resource        Instance  Enable  Microvolts  Load mA")
    for i, (name, kind, instance, uv, ma) in enumerate(expected, 1):
        if arrays.get(name) != (kind, instance, uv, ma):
            raise ValueError("GPU37 mismatch in " + name)
        print(f"{i:2}  {name:5}  {kind:14}  {instance:8}       1  {uv:10}  {ma:7}")
    print("All nine visible GPU37 values match the LK display regulator table.")
    print("The generic table also supports LDO17, absent from the handset capture.")
    print("Reference provenance does not identify the handset bootloader binary.")
    print("Neither this table nor channel close provides an SMPA2 baseline.")

if __name__ == "__main__":
    trace(Path(sys.argv[1]))
