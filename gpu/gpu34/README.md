# GPU34 RPM handshake flags

[GPU33](../gpu33/README.md) observed closed TX and closing RX. In the [Xiaomi kernel](https://github.com/LineageOS/android_kernel_xiaomi_msm8953/blob/lineage-20/drivers/soc/qcom/msm_smd.c), smd_state_change treats that pairing as possible completion of close. smd_named_open_on_edge checks TX fSTATE for an outstanding transition, waits 250 ms if set and can proceed even if it remains set. The [RPM client](https://github.com/LineageOS/android_kernel_xiaomi_msm8953/blob/lineage-20/drivers/soc/qcom/rpm-smd.c) waits for the open event. [Linux v6.16](https://github.com/torvalds/linux/blob/v6.16/drivers/rpmsg/qcom_smd.c) explicitly permits rpm_requests discovery on MSM8953 regardless of peer state. Its reset writes cursors and signals the peer.

GPU34 reads the eight word flags on both halves 21 times at 250 ms intervals. It checks the allocation and queue metadata around each read. The report stays up 45 seconds. Invalid samples stop the watch. Fields shown describe the last accepted sample. Bit positions 0 through 7 are DSR, CTS, CD, RI, HEAD, TAIL, STATE and BLOCKREADINTR. A set TX STATE flag suggests the previous transition may still await acknowledgment. Clear flags cannot prove exclusive ownership.

Only the test program includes handshake.h. It simulates a peer, notifications and a close with no payload. It requires a synthetic ownership epoch, clear pending flags and acknowledgments, and stops on uncertainty. There is no hardware ownership grant in this model. The saved DT interrupt configuration is checked offline. The probe never rings the doorbell or writes channel memory.

## Physical result

All 21 samples matched. TX was closed with cursors 288/288 and flags 0x80 (BLOCKREADINTR only). RX was closing with cursors 120/120 and flags 0xe7 (DSR, CTS, CD, TAIL, STATE, BLOCKREADINTR). TX fSTATE was clear. In the downstream interrupt handler, clearing RX notification flags is conditional on ch_is_open. The RX flags could be left over from earlier activity. They do not prove live traffic or an open channel. Mode 8 in test.c reproduces this report. The conservative simulator refuses this initial condition even with a synthetic owner. No live handshake was attempted.

## Reproduction

Use [GPU32 build instructions](../gpu32/README.md) with a fresh output directory and final argument 34.

```bash
bash gpu32/test.sh "$POS/work/live.dtb"
bash gpu32/build.sh "$repo" "$upstream" "$base/gpu29" "$dtb" "$base/gpu34-new" "$POS/work/live.dtb" 34
```

Fastboot accepted the temporary image with SHA-256 `084a8e6f04e0ff755a6f1e6173a5b5fee5039365f9a4856d8d59544a17ca54cb`. GPU29 media remains unchanged.
