"""Validate GPU32 transport resources from Vince's saved hardware description."""
import subprocess, sys
dt=sys.argv[1]
def check(node,key,expected):
    typ='s' if isinstance(expected,str) else 'u'
    words=subprocess.check_output(['fdtget','-t',typ,dt,'/soc/'+node,key],text=True).split()
    value=' '.join(words) if typ=='s' else list(map(int,words))
    if value!=expected:
        raise SystemExit(f'{node} {key}: expected {expected}, got {value}')
sm='qcom,smem@86300000'
check(sm,'reg-names','smem irq-reg-base aux-mem1 smem_targ_info_reg')
check(sm,'reg',[0x86300000,0x100000,0xb011008,4,0x60000,0x8000,0x193d000,8])
check(sm+'/qcom,smd-rpm','qcom,smd-edge',[15])
check(sm+'/qcom,smd-rpm','qcom,smd-irq-offset',[0])
check(sm+'/qcom,smd-rpm','qcom,smd-irq-bitmask',[1])
check(sm+'/qcom,smd-rpm','interrupts',[0,168,1])
check('qcom,rpm-smd','rpm-channel-name','rpm_requests')
check('qcom,rpm-smd','rpm-channel-type',[15])
check('qcom,rpm-smd/rpm-regulator-smpa2','qcom,resource-name','smpa')
check('qcom,rpm-smd/rpm-regulator-smpa2','qcom,resource-id',[2])
print('Vince SMEM, RPM edge and regulator references verified')
