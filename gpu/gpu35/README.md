# GPU35 control-only RPM handshake

GPU35 is the first experiment that can change live SMD control fields. Use a temporary boot with GPU29 media only after explicit consent. Keep GPU34 for read-only diagnosis. No FIFO data is read or written. The RPM channel carries shared services, so a failed transaction may require a forced restart. No voltage, clock or bandwidth requests are issued.

## Handoff evidence and limitations

- [LK target cleanup](https://github.com/msm8953-mainline/lk2nd/blob/main/target/msm8953/init.c) calls rpm_smd_uninit when SMD support is enabled. [LK smd_uninit](https://github.com/msm8953-mainline/lk2nd/blob/main/platform/msm_shared/smd.c) waits for a close event. The final interrupt in CLOSED can return before clearing incoming state. This is reference source. The exact handset bootloader build is unknown.
- [Downstream msm_smd.c](https://github.com/LineageOS/android_kernel_xiaomi_msm8953/blob/lineage-20/drivers/soc/qcom/msm_smd.c) tracks available channels in local lists. It can finish closing on TX closed and RX closing. It clears incoming events while open. One allocation reference does not convey a lock.
- The probe runs once, before EFI, in a single-threaded U-Boot build with no linked RPM SMD client. It checks boot CPU affinity, IRQ and FIQ masks, and twice queries PSCI AFFINITY_INFO for all eight cores. Only CPU0 may be on. The local checks cannot independently exclude secure firmware or concurrent access between samples.
- The [LK header](https://github.com/msm8953-mainline/lk2nd/blob/main/platform/msm8953/include/platform/iomap.h) refers to 0x0b111008. GPU35 uses the handset DT irq-reg-base 0x0b011008 with offset zero and mask 1. This agrees with [Linux msm8953.dtsi](https://github.com/torvalds/linux/blob/v6.16/arch/arm64/boot/dts/qcom/msm8953.dtsi) mailbox channel zero and the [APCS driver](https://github.com/torvalds/linux/blob/v6.16/drivers/mailbox/qcom-apcs-ipc-mailbox.c) offset 8. The other address is never tried.

## Expected sequence

Five matches to the exact GPU34 state are required over one second. Any mismatch skips all writes. RX 0xe7 is accepted only in this specific context. Local RX tail and TX head are reset on opening. Peer cursors must reach zero. The probe requires a fresh RX opened state and a cleared TX state flag before announcing opened. It clears inherited RX TAIL and STATE only while open, then requests close. The final local BLOCKREADINTR bit is restored after close acknowledgment. The cursors are expected to be zero after the protocol reset. Old cursor values are never replayed.

Photograph the report. Zero signals means the guard skipped the experiment. One signal means opening was requested, two means opened was announced and three means close was requested. Check the result line for actual acknowledgment. A post-write failure intentionally stops before Windows without retrying. Hold Power to restart. A skipped or successful attempt waits 45 seconds before GPU29 WinPE. Success establishes control-plane exchange only.

## First Vince result

The phone reported **Open and close acknowledged**. All five checks passed with CPU mismatch mask 00 and initial TX/RX flags 0x80/0xe7. Three signals produced 3 ms of accumulated polling delay. The peer state mask 0x14 records opened (2) and closing (4). Final TX was closed (0) with pending 0. RX was closing (4) with pending 1. Both head/tail pairs were 0/0. This confirms the control exchange without a payload or power request. The test fixture splits the observed delay evenly because individual response times were not recorded.

## Validation

Use [GPU32 prerequisites](../gpu32/README.md) and run from the Vince GPU directory with an unused output path.

```bash
bash gpu32/test.sh "$POS/work/live.dtb"
bash gpu32/build.sh "$repo" "$upstream" "$base/gpu29" "$dtb" "$base/gpu35-new" "$POS/work/live.dtb" 35
```

The same handshake code runs against a synthetic peer in test.c. Tests cover all 16 single flag changes, CPU and interrupt guards, changed allocation, busy cursors, direct and delayed open, timeouts at every stage, reset, unexpected data, local interference and a second invocation. The mock checks every write destination. Real mailbox delivery and peer behavior require hardware testing.

Initial image SHA-256 is `b6ec0f729062d4b63893746e2c7dac0ac97fe404b6b8f104679765d7562b25b3`.
