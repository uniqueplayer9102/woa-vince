# GPU30 GCC snapshot

The decoder consumes nine previously sampled 32-bit words. It never touches hardware. Each set bit identifies a failed conservative check. A clear mask cannot establish safe GPU access. A snapshot says nothing about subsequent power transitions, interconnect votes, resets, firewall permissions, SMMU setup or firmware. Keep GPU reads and all writes disabled.

| Bit | GCC byte offset | Source | Required observation |
|---|---|---|---|
| 0 | 0x5904c | OXILI CX | power on, collapse clear |
| 1 | 0x5901c | OXILI GX | power on, collapse clear |
| 2 | 0x5b00c | GX clamp | bit 0 clear |
| 3 | 0x59020 | GFX3D | enabled and running |
| 4 | 0x59028 | AHB | enabled and running |
| 5 | 0x59034 | BIMC GFX | enabled and running |
| 6 | 0x59030 | BIMC GPU | enabled and running |
| 7 | 0x59040 | TIMER | enabled and running |
| 8 | 0x59044 | AON | enabled and running |

The saved `work/live.dtb` declares GCC at 0x01800000 with size 0x80000. The kgsl node's vddcx and vdd phandles resolve to 0x0185904c and 0x0185901c. GX also declares a parent supply and a root clock requirement. The kgsl chip ID 0x05000600 comes from the device tree. Linux [find_chipid](https://github.com/torvalds/linux/blob/master/drivers/gpu/drm/msm/adreno/adreno_device.c) uses the compatible string or legacy chipid property. The [A5xx register description](https://github.com/torvalds/linux/blob/master/drivers/gpu/drm/msm/registers/adreno/a5xx.xml) names VBIF_VERSION and RBBM_STATUS. Neither identifies the Adreno model. No chip ID register was established.

The [MSM8953 GPU node](https://github.com/torvalds/linux/blob/master/arch/arm64/boot/dts/qcom/msm8953.dtsi) supplies the clock order. [GCC](https://github.com/torvalds/linux/blob/master/drivers/clk/qcom/gcc-msm8953.c) gives the offsets. [GDSC](https://github.com/torvalds/linux/blob/master/drivers/clk/qcom/gdsc.c) defines power bit 31, collapse bit 0 and clamp bit 0. For clocks we require enable bit 0 set and CLK_OFF bit 31 clear. Linux [clk_branch2_check_halt](https://github.com/torvalds/linux/blob/master/drivers/clk/qcom/clk-branch.c) also accepts NOC FSM state 2 in bits 30–28. The decoder flags this case if CLK_OFF remains set.

Run `cc -std=c11 -Wall -Wextra -Werror test_gcc30.c -o test_gcc30 && ./test_gcc30` for synthetic host checks.
