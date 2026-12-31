# GPU37 | Decode historical regulator requests

GPU37 reuses the GPU36 read-only capture and packet parser. It requires
the same three active requests, in the same order, with matching ACKs
and 76/64 byte wire/declared sizes. Two guarded captures 100 ms apart
must match. Each request must have three distinct scalar keys. The report
omits the twelve trailing bytes and shows no values if validation fails.

Photograph all nine rows during the 45 second pause. Key words are hex,
values are unsigned decimal. The [MSM8953 regulator driver](https://github.com/LineageOS/android_kernel_xiaomi_msm8953/blob/lineage-20/drivers/regulator/rpm-smd-regulator.c#L130-L145)
defines the labels. Unknown keys retain their numeric identity and value.
The handset report showed three matching ACKs. All requested voltages
matched the saved device tree.

| Request | Resource | Requested and DT initial uV | Enable | Load mA |
|---|---|---:|---:|---:|
| 1 | LDOA3 | 925000 | 1 | 17 |
| 2 | LDOA6 | 1800000 | 1 | 100 |
| 3 | SMPA3 | 1225000 | 1 | 19 |

A bootloader request does not measure actual
voltage or establish the aggregate vote. SMPA3 is distinct from GPU CX
on SMPA2. This code cannot send requests or establish channel ownership.

## Build and validation

Use the GPU36 build procedure with version 37 and a fresh output directory.
The shared build copies GPU36 snapshot.h as history36.h. The GPU29 WIM
stays in place. Native sanitizer and QEMU ARM64 tests passed with handset
key values and synthetic ACK order and trailing words.

Phone image SHA-256
`4209901e7d7710e12b6f668e435957f22ae4ae8bdac0fd3bd54b618a7d60d348`
