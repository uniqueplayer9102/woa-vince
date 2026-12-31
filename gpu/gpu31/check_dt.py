"""Check Vince's saved hardware description before building the phone image."""
import re
import subprocess
import sys

dts = subprocess.check_output(['dtc','-q','-I','dtb','-O','dts',sys.argv[1]], text=True)
def node(label):
    matches=re.findall(r'^\s*'+re.escape(label)+r' \{\n([^{}]*?)(?:\}|\{)',dts,re.M)
    if len(matches)!=1:
        raise ValueError(label)
    return matches[0]
def cells(block,key):
    value=re.search(r'^\s*'+re.escape(key)+r' = <([^>]+)>;',block,re.M)
    return [int(x,0) for x in value[1].split()]
def check(ok, label):
    if not ok:
        raise ValueError(label)
def link(source,prop,target):
    check(cells(source,prop)==cells(target,'phandle'),prop)
gpu=node('qcom,kgsl-3d0@1c00000')
gcc=node('qcom,gcc-gfx@1800000')
gx=node('qcom,gdsc@185901c')
cx=node('qcom,gdsc@185904c')
ldo=node('ldo@185f000')
rpm=node('regulator-s2-level')
mem=node('regulator@194415c')
check(cells(gpu,'qcom,chipid')==[0x5000600],'chip')
for block,base,size in [(gcc,0x1800000,0x80000),(gx,0x185901c,4),(cx,0x185904c,4),
                        (ldo,0x185f000,0x30),(mem,0x194415c,4)]:
    check(cells(block,'reg')[:2]==[base,size],hex(base))
link(gpu,'vddcx-supply',cx)
link(gpu,'vdd-supply',gx)
link(gx,'parent-supply',ldo)
link(gcc,'vdd_gfx-supply',ldo)
link(ldo,'vdd-cx-supply',rpm)
link(ldo,'mem-acc-supply',mem)
check('qcom,force-enable-root-clk;' in gx and 'core_root_clk' in gx,'root')
check('pm8953_s2_level' in rpm and 'qcom,msm8953-gfx-ldo' in ldo,'regulators')
pairs=cells(gcc,'qcom,gfxfreq-corner')
print('DT limits only: Hz, corner, RPM CX level, memory corner, LDO allowed')
for hz,corner in zip(pairs[::2],pairs[1::2]):
    if corner:
        print(hz,corner,hex(cells(ldo,'qcom,vdd-cx-corner-map')[corner-1]),
              cells(ldo,'qcom,mem-acc-corner-map')[corner-1],
              cells(ldo,'qcom,ldo-enable-corner-map')[corner-1])
