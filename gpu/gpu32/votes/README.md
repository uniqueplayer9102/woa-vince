# GPU32 offline vote model

Run from this directory in WSL with device-tree-compiler installed.

```sh
set -e
out=$(mktemp -d)
python3 -B profile_dt.py ../../../live.dtb > "$out/profile.inc"
cmp "$out/profile.inc" profile.inc
cc -std=c11 -Wall -Wextra -Werror -pedantic -fsanitize=undefined test.c -o "$out/test"
"$out/test"
```

The generator resolves KGSL frequency and bus indices from Vince's saved device tree. It joins them with the graphics clock frequency ceilings, LDO maps, and PM8953 S2 level regulator. For example, KGSL level 4 requests 320 MHz, corner 3, CX level 0x80, memory corner 1 and bus case 4 (peak 3379200 KBps). The LDO enable flag permits a mode subject to calibration. The 19.2 MHz idle entry has zero bus demand and cannot start a transaction.

The vendor tree describes resource smpa 2 and a level regulator with set mask 3. Linux [MSM8953 GPU interconnects](https://github.com/torvalds/linux/blob/v6.16/arch/arm64/boot/dts/qcom/msm8953.dtsi) specify OXILI to EBI with RPM_ALWAYS_TAG and APPS_PROC to GPU_CFG with RPM_ACTIVE_TAG. This simulation represents CX and the DDR path in active and sleep contexts, and the configuration path in active context. The DT bus endpoints 26 and 512 identify a vendor path. They cannot be used as RPM wire IDs. Interconnect providers normally aggregate client votes and program multiple resources. The model simply takes the maximum of a known prior floor and the modeled client floor per path. Test configuration bandwidth values are synthetic.

Initialize one zeroed transaction per simulated session. Supply a nonzero exclusive lease epoch and all five known prior floors. Poll next_vote until it produces no further change, then inspect phase. Match each completion to the pending ID in the same session. HELD means the model has acknowledged every requested floor. It says nothing about actual regulator, memory accelerator, clocks or GPU state. Release requires quiescence. A definitely unapplied acquisition rolls acknowledged changes back in reverse order. Loss of ownership, a changed baseline, ambiguous completion (including timeout) or failed restoration leaves the transaction UNCERTAIN and preserves the outstanding record. That state requires external reconciliation. No blind resend or zero vote is valid.

The 1344 cases combine seven active levels, 32 patterns of pre-existing higher floors and six choices of failure point including success. Additional tests exercise missing evidence, stale IDs, lease changes, unknown outcomes and failed restoration.

No transport is connected. A live implementation still needs an exclusive application-side vote manager with aggregate baselines, verified active/sleep semantics, bus provider translation, calibrated supply control and a recovery plan. GPU31 readings establish none of these.
