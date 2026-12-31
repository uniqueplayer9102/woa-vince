# GPU38 | Shared CX baseline investigation

GPU38 runs on the development machine. No handset image or RPM writes are
needed. [The report](report.txt) compares the saved vendor DTB with the
kernel referenced by the examined postmarketOS package. It does not identify
which kernel was previously installed on this phone.

## Result

Replaying the GPU37 report gives no SMPA2 fields. LDOA3, LDOA6 and SMPA3
are distinct resources. An empty FIFO and a successful GPU35 handshake
cannot establish the previous application processor requests or continued
ownership. The graphics CX power switch in GCC is separate from the
shared CX supply. A switch reading of off does not imply a zero level.

Vince's vendor DT links five clients directly to the regular level regulator
and a cooling device to the floor regulator. DT references describe possible
clients. They do not show which clients are running. The regular and floor
nodes have set mask 3 and the active-only node has mask 1.

The [Vince package](https://gitlab.com/postmarketOS/pmaports/-/blob/master/device/community/device-xiaomi-vince/APKBUILD)
selects [linux-postmarketos-qcom-msm8953](https://gitlab.com/postmarketOS/pmaports/-/blob/master/device/community/linux-postmarketos-qcom-msm8953/APKBUILD).
The inspected recipe selected v6.11.1-r0. Its [power driver](https://github.com/msm8953-mainline/linux/blob/v6.11.1-r0/drivers/pmdomain/qcom/rpmpd.c)
maps CX and the active-only peer to SMPA2 vlvl. It separately tracks the
vfl floor. It combines peer demands by maximum per set and uses a high
temporary request before synchronization. That temporary request is a
Linux policy decision and cannot reveal the inherited value. The
[SMD transport](https://github.com/msm8953-mainline/linux/blob/v6.11.1-r0/drivers/soc/qcom/smd-rpm.c)
exports a write operation with replies. It exposes no prior-vote query.

The [SoC DTS](https://github.com/msm8953-mainline/linux/blob/v6.11.1-r0/arch/arm64/boot/dts/qcom/msm8953.dtsi)
uses active tags on both GPU paths in this revision. The Linux v6.16
reference used by GPU32 instead uses an always tag on the memory path.
The two compared numeric columns agree at 320 and 650 MHz. Neither agreement
establishes bandwidth aggregation, speed bin eligibility or a safe start rate.
The [clock driver](https://github.com/msm8953-mainline/linux/blob/v6.11.1-r0/drivers/clk/qcom/gcc-msm8953.c)
makes GX a child of the graphics CX switch.

## Code and tests

cx.h is an offline model of already decoded, acknowledged AP records.
It tracks enable, level and floor separately per set and invalidates a
session on ambiguous replies. The completeness, ownership and synchronization
flags are synthetic test inputs. It conservatively requires explicit values
for both sets, even where Linux may omit a field or inherit a default.
It cannot infer omitted values or certify live hardware readiness.

Run from work/vince-gpu in WSL with dtc and fdtget. The audit checks hashes
before parsing the pinned kernel sources. Only the numerical report and
test code are stored here.

```sh
set -eo pipefail
ref=$(mktemp -d)
url=https://raw.githubusercontent.com/msm8953-mainline/linux/v6.11.1-r0
curl -fsSL "$url/arch/arm64/boot/dts/qcom/msm8953.dtsi" -o "$ref/msm8953.dtsi"
curl -fsSL "$url/include/dt-bindings/power/qcom-rpmpd.h" -o "$ref/qcom-rpmpd.h"
python3 gpu38/audit.py ../live.dtb "$ref" | diff -u gpu38/report.txt -
bash gpu32/test.sh ../live.dtb
```

Set ARM64_SYSROOT as for GPU32 to also run ARM64 tests. The GPU37 replay,
64 coverage masks, 56 hypothetical projections and failure cases passed
on native sanitizers and ARM64 QEMU.

## Next evidence

Trace where the boot firmware establishes the application processor's
initial SMPA2 requests. Look for an authoritative owner handoff or a
documented per-set AP record before considering a live transition.
A regulator summary from a running Linux system would describe Linux's
own requests after takeover. It cannot reconstruct the prior Fastboot state.
