"""Require the Vince CPU topology and PSCI conduit before building GPU35."""
import subprocess
import sys

def prop(node, key, kind='s'):
    return subprocess.check_output(['fdtget','-t',kind,sys.argv[1],node,key],text=True).strip()

if prop('/psci','method')!='smc' or prop('/psci','compatible')!='arm,psci-1.0':
    raise SystemExit('Unexpected PSCI')
cpus={f'cpu@{n:x}' for n in (0,1,2,3,256,257,258,259)}
nodes=subprocess.check_output(['fdtget','-l',sys.argv[1],'/cpus'],text=True).split()
if {n for n in nodes if n.startswith('cpu@')} != cpus:
    raise SystemExit('CPU topology mismatch')
for n in cpus:
    node='/cpus/'+n
    if prop(node,'enable-method')!='psci' or prop(node,'reg','x')!=n[4:]:
        raise SystemExit('Unexpected affinity '+n)
print('Vince PSCI and eight CPU affinities verified')
