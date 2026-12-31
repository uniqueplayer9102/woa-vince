# GPU32 shared memory discovery

GPU30 and GPU31 showed the graphics power domains and clock root off on Vince. Before attempting to power Adreno 506, check whether the bootloader can locate the Qualcomm Resource Power Manager (RPM) channel. The saved device tree names `rpm_requests` on SMD edge 15. A channel listing alone cannot establish ownership or the current shared regulator settings.

## Phone probe

After the eMMC read passes, the probe examines SMEM metadata through two read-only, non-executable mappings. It supports the v11 global heap with allocation tables 13 and 266. It inspects the channel description and cursors without consuming messages or changing channel state. The probe sends no power requests. The [codec](codec/README.md), [FIFO model](ring/README.md) and [vote model](votes/README.md) run only in offline tests.

Photograph the 30-second report including the result line. Boot then continues to GPU29 WinPE. A stalled read may require holding Power to restart.

| Result | Interpretation |
| --- | --- |
| Two matching snapshots | Metadata matched 100 ms apart. Check both states, cursors and the size of the info item. 88 bytes means word flags and 40 means byte flags. |
| Changed during sampling | At least one field differed. The display shows the first sample. Treat the channel as potentially in use. |
| SMEM header or Unsupported heap | Check initialization and the upper 16 bits of the version. A partitioned v12 layout needs a different parser. |
| No packet channel | No referenced packet entry met the name and edge filters. This cannot establish that RPM is absent. |
| Other error | Discovery stopped at a validation failure. Later fields can be zero because the probe never read them. |

State values 0 through 6 mean closed, opening, opened, flushing, closing, reset and reset-opening. Even an empty open channel may belong to another client. Confirm the wire version, ownership, aggregate active and sleep settings, and interconnect paths before considering power changes. Windows still uses software rendering.

## Reproduce under Linux or WSL

Run from the Vince GPU directory. Use absolute paths. Set POS to the parent workspace, base to the media root and upstream to U-Boot at `e50b1e8715011def8aff1588081a2649a2c6cd47`. Use the phone cross compiler environment. The build needs GPU29's patch, the saved live DTB, the pinned stock DTB and an unused output directory.

```bash
repo="$POS/woa-vince"
dtb="$POS/work/ios-rebivincek/vince/prebuilt/stock-appended.dtb"
bash gpu32/test.sh "$POS/work/live.dtb"
bash gpu32/build.sh "$repo" "$upstream" "$base/gpu29" "$dtb" "$base/gpu32-new" "$POS/work/live.dtb"
# To verify again, set tree to the source tree printed by build.sh
bash gpu32/verify.sh "$tree" "$base/gpu29" "$dtb" "$base/gpu32-new"
```

The test script checks the saved hardware profile with fdtget and runs eight suites including the GPU33 and GPU34 monitors and GPU35 handshake under ASan and UBSan. To also run static ARM64 copies under qemu-aarch64 with aarch64-linux-gnu-gcc, stage the Ubuntu cross libraries in a private directory.

```bash
cross=$(mktemp -d)
(cd "$cross" && apt download libc6-dev-arm64-cross linux-libc-dev-arm64-cross libc6-arm64-cross &&
    for pkg in *.deb; do dpkg-deb -x "$pkg" sysroot || exit 1; done)
ARM64_SYSROOT="$cross/sysroot" bash gpu32/test.sh "$POS/work/live.dtb"
```

These tests exercise mock reads, screen output, 1,344 policy combinations and 224 synthetic exchanges including lost replies and uncertain restoration. QEMU user mode does not exercise real SMEM or GPU hardware.

## First temporary boot

Vince returned two matching snapshots 100 ms apart. SMEM version 0x000b0000 was initialized. Table 13 held `rpm_requests` CID 4 with flags 0x20f and one reference. The 88-byte info pair at 0x60000 uses word flags. The FIFO at 0x60800 has 1,024 bytes per direction.

TX was closed (0) with head and tail both 288. RX was closing (4) with head and tail both 120. Both queues were empty over the two observations. This does not establish whether the peer finishes closing later. A follow-up should track transitions over a longer interval before attempting any handshake. The [screen replay](test.c) uses the observed fields and synthetic table placement.

The first two screen rows retained trailing characters from previous messages. The first line ends at “read only” and the second at “initialized 1”.

Fastboot accepted the image after product and installed WIM verification. No partition was flashed. SHA-256 values for that run follow.

| File | SHA-256 |
| --- | --- |
| vince-gpu32.img | `f2793c451b1bf67c044917ac4f43aea27088fd4453f81775f9b2c75b8194bacc` |
| gpu32.patch | `6883d5b9d9a3c4eef91a6c7c5418de2517c9b887bbddbf9f3fcb50da69dbb99e` |
| GPU29 boot.wim | `3abb9e9d0e5f2653616c4ce5c7e3e533fed1526eeb957393c38eab2d3616f32d` |

Layout references are Linux v6.16 [smem.c](https://github.com/torvalds/linux/blob/v6.16/drivers/soc/qcom/smem.c) and [qcom_smd.c](https://github.com/torvalds/linux/blob/v6.16/drivers/rpmsg/qcom_smd.c).
