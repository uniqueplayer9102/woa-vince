# Offline RPM v0 codec

Run these checks from this directory in WSL. The second uses the sibling SMD ring emulator.

```sh
cc -std=c11 -Wall -Wextra -Werror -pedantic test.c -o /tmp/vince-codec && /tmp/vince-codec
cc -std=c11 -Wall -Wextra -Werror -pedantic -DRPM32_WITH_RING -fsanitize=address,undefined test.c -o /tmp/vince-codec-ring && /tmp/vince-codec-ring
```

`rpm32_cx` builds 40 bytes in a caller-supplied host buffer. The little-endian fields are service `req\0`, payload length 32, nonzero message ID, active set 0, resource `smpa`, instance 2, data length 12, key `vlvl`, value length 4 and one level. The six distinct accepted level codes come from GPU31's saved device tree. These are symbolic RPM levels. The encoder rejects other levels or short buffers with -1. The SMD packet header belongs to the ring layer.

`rpm32_ack` expects a complete RPM payload. It checks the outer length, four-byte alignment, each padded record and the matching `msg#`. A matching `err\0` yields RPM32_NACK. A different message ID yields RPM32_STALE. Unknown or duplicate records and malformed lengths fail closed. The conservative size limit is below 256 bytes for both directions. v1 and other services are unsupported.

All vectors are synthetic. The saved `qcom,rpm-smd` node names `rpm_requests` on edge 15 and has no protocol-version register. The downstream driver defaults to v0 unless it reads the v1 marker. The device's actual traffic has not been sampled. The codec implements no live transport, shared CX vote aggregation, enable transaction, sleep vote or timeout handling. Never use the GPU's requested level alone to replace a shared CX vote.

## Wire references

- [Android common smd-rpm.c](https://android.googlesource.com/kernel/common/+/refs/heads/android-mainline/drivers/soc/qcom/smd-rpm.c) defines the request layout and aligned response iteration in `qcom_rpm_smd_write` and `qcom_smd_rpm_callback`.
- [Xiaomi MSM8953 rpm-smd.c](https://github.com/LineageOS/android_kernel_xiaomi_msm8953/blob/lineage-20/drivers/soc/qcom/rpm-smd.c) defines both protocol versions and the v0 ACK header.
- [Linux rpmpd.c](https://github.com/torvalds/linux/blob/master/drivers/pmdomain/qcom/rpmpd.c) maps MSM8953 VDDCX to `cx_s2a_lvl`, shows the key/value layout and aggregates active and sleep peers.
- [Linux smd-rpm.h](https://github.com/torvalds/linux/blob/v6.16/include/linux/soc/qcom/smd-rpm.h) defines active and sleep flags and resource identifiers.
