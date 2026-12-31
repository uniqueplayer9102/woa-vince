# GPU31 graphics supply and root clock

GPU30 found both graphics domains collapsed, clamp asserted and all six branches off. GPU31 runs after the same storage checks and takes two snapshots with a 100 ms delay between passes. Photograph the lower screen during the 30 second pause. In case of a stall, record the last sample number and address. The prior GPU29 Windows dialog is expected afterwards.

## Handset result

Both pre-Windows samples matched (changed mask 000). CX, GX, the GX clamp and GFX3D matched GPU30. ROOT_CMD 0x80000000 and ROOT_CFG 0 show that XO is selected while the root is off. SW_CTRL 0x80000038 has the LDO I/O clamp and power-down bits set. This clamp is separate from GX isolation. SW_STAT and LDO_VREF read zero. The three status flags were clear, but these values do not establish the upstream PM8953 S2 voltage. The [host test](test.c) replays the two columns.

## Interpretation

All offsets are bytes from 0x01800000. The first three rows repeat CX, GX and clamp from GPU30. ROOT_CMD at +0x59000 uses bit 31 for off and bit 0 for update. ROOT_CFG at +0x59004 selects a parent with bits 10–8 and a raw divider with bits 4–0. An inactive root can have a programmed parent. GFX3D at +0x59020 is the downstream branch. The last three rows use the separately described graphics LDO at 0x0185f000. VREF (+0x18) and switch control (+0x1c) are raw programmed values. Switch status (+0x28) provides LDO ready, bypass switch acknowledgement and reference settled in bits 2, 1 and 4. The summary uses sample two. Changed bit 0 represents CX, bit 8 represents switch status. These fields cannot measure voltage, establish an RPM vote or authorize GPU access.

## Power dependencies

The saved device tree links KGSL vddcx to CX and vdd to GX. GX requires the graphics root clock and shares its parent regulator with GCC graphics. The downstream driver requests the PM8953 S2 level over RPM before choosing LDO or bypass mode. Its corner transitions also coordinate the memory accelerator. For example the 320 MHz entry maps to corner 3, CX level 0x80 and memory corner 1. These are policy values, not measurements. The LDO voltage depends on calibration. No GPU31 code reads fuses, accesses the memory accelerator, sends RPM messages or writes clock or regulator settings.

Mainline GDSC deasserts the GX clamp, requests domain power, polls for acknowledgement and configures retention. Downstream sets up the clamp in its clock driver. Neither sequence alone supplies the missing regulator and bus votes. Before implementing transitions, establish RPM ownership, safe votes for both the GPU-to-memory and CPU-to-GPU paths, coordinated memory settings and a timeout/rollback path. Keep SMMU and command submission separate.

- [Linux MSM8953 interconnects and operating points](https://github.com/torvalds/linux/blob/v6.16/arch/arm64/boot/dts/qcom/msm8953.dtsi)
- [Clock controller](https://github.com/torvalds/linux/blob/master/drivers/clk/qcom/gcc-msm8953.c), [root clock fields](https://github.com/torvalds/linux/blob/v6.16/drivers/clk/qcom/clk-rcg2.c) and [domain sequence](https://github.com/torvalds/linux/blob/v6.16/drivers/clk/qcom/gdsc.c)
- [Downstream graphics supply](https://github.com/LineageOS/android_kernel_xiaomi_msm8953/blob/lineage-20/drivers/regulator/msm_gfx_ldo.c) and [graphics clocks](https://github.com/LineageOS/android_kernel_xiaomi_msm8953/blob/lineage-20/drivers/clk/msm/clock-gcc-8953.c)

## Build

Use the GPU30 cross environment from work/vince-gpu. Pass absolute paths. The script checks the saved DTB links and packages the stock DTB. Use the existing GPU29 boot.wim and temporary Fastboot boot only.

```bash
cc -std=c11 -Wall -Wextra -Werror gpu31/test.c -o build/test31 && build/test31
bash gpu31/build.sh "$repo" "$upstream" "$base/gpu29" "$POS/work/ios-rebivincek/vince/prebuilt/stock-appended.dtb" "$base/gpu31-new" "$POS/work/live.dtb"
```

Local GPU31 image SHA-256 is 1598e0e780d08a66255a0e937ad74803111599359859e8ac75d196618906f180.
