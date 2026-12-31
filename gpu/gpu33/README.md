# GPU33 RPM channel monitor

GPU32 saw TX closed and RX closing across 100 ms. GPU33 checks whether that persists for 30 seconds. It reuses the GPU32 metadata reader and read-only mappings. It does not open the channel, inspect FIFO contents or change power settings.

After VINCE READ PASS, watch the timer. Photograph the final report when “Photo now” appears. It stays up for another 30 seconds before continuing to GPU29 WinPE. A normal run takes about one minute longer than GPU29. If the phone hangs, hold Power to restart.

## Vince result

The phone recorded 301 valid samples ending at 30,000 ms. Table 13, CID 4, flags 0x20f and one reference matched GPU32. TX stayed closed (mask 0x01) and RX stayed closing (mask 0x10) at every sample. TX head/tail stayed at 288/288 and RX at 120/120. No sample showed queued data or cursor movement. Mode 0 in test.c replays this report.

This run does not identify why the remote side remains in state 4. Before attempting a handshake, compare the downstream SMD open and close logic with this state pair and establish channel ownership. No power requests were sent.

## Reading the report

- 301 samples cover t=0 through t=30 seconds at nominal 100 ms intervals. The timer measures elapsed milliseconds. Transitions between samples can be missed.
- State masks are hexadecimal. Bit n means state n was observed. TX 01 and RX 10 mean only closed and closing respectively. RX 11 means both closing and closed were seen.
- State changes count intervals when either state differed. First and last times refer to detection. Cursor changes count intervals when any head or tail differed. Nonempty samples count observations where either side had unequal head and tail.
- Metadata changes, invalid cursors or failed discovery end monitoring early. The displayed totals include only accepted samples. Even a stable empty channel gives no permission to send messages or alter shared power votes.

## Build and test

Use the [GPU32 prerequisites](../gpu32/README.md) and run from the Vince GPU folder. The final argument 33 selects the monitor. Omitting it builds GPU32.

```bash
bash gpu32/test.sh "$POS/work/live.dtb"
bash gpu32/build.sh "$repo" "$upstream" "$base/gpu29" "$dtb" "$base/gpu33-new" "$POS/work/live.dtb" 33
```

The monitor test holds the GPU32 observation constant, then exercises synthetic state transitions with identical endpoints, brief queue activity, a reference count change and unsupported SMEM. Set ARM64_SYSROOT as documented for the ARM64 QEMU replay.

Initial phone image SHA-256 is `1684ab0e4b32d1742d0b39fc4a3621a973ba5987bc7f631bba4dda27c3c18b42`. Pair only with the unchanged GPU29 WIM. Use temporary Fastboot boot only.
