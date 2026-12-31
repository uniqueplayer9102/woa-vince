"""Read only GPU properties from a saved Vince DTB. Requires fdtget."""
import json
import subprocess
import sys

gpu = '/soc/qcom,kgsl-3d0@1c00000'
iommu = '/soc/qcom,kgsl-iommu@1c40000'
levels = gpu + '/qcom,gpu-pwrlevels'

def get(node, prop, kind='u'):
    words = subprocess.check_output(
        ['fdtget', '-t', kind, sys.argv[1], node, prop], text=True).split()
    return words if kind == 's' else list(map(int, words))

def region(node):
    base, size = get(node, 'reg')
    return {'base': hex(base), 'bytes': size}

chip, = get(gpu, 'qcom,chipid')
if chip != 0x05000600:
    sys.exit('Expected an Adreno 506 DTB')
freq = {}
for name in subprocess.check_output(['fdtget', '-l', sys.argv[1], levels], text=True).split():
    path = levels + '/' + name
    index, = get(path, 'reg')
    hz, = get(path, 'qcom,gpu-freq')
    freq[index] = hz
initial, = get(gpu, 'qcom,initial-pwrlevel')
print(json.dumps(dict(model='Adreno 506', chip_id=f'0x{chip:08x}',
    gpu=region(gpu), smmu=region(iommu), interrupt_cells=get(gpu, 'interrupts'),
    clocks=get(gpu, 'clock-names', 's'), supplies=get(gpu, 'regulator-names', 's'),
    dt_power_levels_hz=freq, dt_initial_hz=freq[initial]), indent=2))
