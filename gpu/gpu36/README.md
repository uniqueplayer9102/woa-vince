# GPU36 | Historical RPM packet check

GPU35 confirmed the channel open and close handshake on Vince. It also reset
the cursors. Run GPU36 on its own from Fastboot with the GPU29 WIM still
staged. The diagnostic uses GPU32 read-only mappings and never opens the
channel or writes the mailbox.

GPU36 expects the GPU34 handoff, including empty TX at byte 288 and RX at
byte 120, states 0/4 and flags 80/e7 hex. It checks metadata before and
after each copy, then compares the two copies taken 100 ms apart. Only the
two completed prefixes are sampled. Equality cannot establish ownership,
freshness or absence of changes between samples.

## Reading the screen

Photograph the report during the 45 second pause. Each TX row gives the
message ID, resource type and instance in hex, then set, wire/declared
payload bytes (both exclude the 20 byte SMD header), key count and ACK bit.
A parse failure reports the side and byte offset. Rows may be partial on error.

Strict v0 requires well-formed aligned requests and a one-to-one match with
simple msg# acknowledgments. The alternative +12 result counts requests
with twelve unexplained trailing bytes. The [LK sender](https://github.com/msm8953-mainline/lk2nd/blob/main/platform/msm_shared/rpm-smd.c)
copies 28 bytes of headers plus data and sends 40 bytes plus data.
The diagnostic skips those extra bytes without interpreting them. Neither
result proves a new live exchange, safe regulator settings or acceleration.

## Reproduce

Run gpu32/test.sh with the saved live DTB and ARM64_SYSROOT set for the
QEMU pass. Use gpu32/build.sh with the same GPU29 base, stock DTB, fresh
output directory, saved live DTB and final version argument 36. The build
runs gpu32/verify.sh automatically.

Local phone image SHA-256
`d75daa4ea5730c85ebd009edbcc5413d4f8d6c2e1903f78e497572187c1a12c9`

Native sanitizer and emulated ARM64 tests passed.

## Vince result

All three active requests matched ACKs. Each contained three keys and
occupied 76 wire bytes for 64 declared bytes. Including the SMD headers,
three requests account for 288 TX bytes and three replies for 120 RX bytes.

| ID | Resource | Saved phone DT regulator |
|---|---|---|
| 1 | ldoa 3 | pm8953_l3 |
| 2 | ldoa 6 | pm8953_l6 |
| 3 | smpa 3 | pm8953_s3 |

The observed requests do not include smpa 2, the CX resource in the GPU
model. The replay test reproduces visible fields with synthetic key data
and ACK order. The photo does not establish the requested voltages.
