# GPU39 | Bootloader RPM request provenance

The nine values photographed in GPU37 match the MSM8953 LK display
regulator table exactly, including the unusual loads of 17 and 19 mA.
The order also matches regulator_enable with LDO17 omitted. This identifies
a matching public implementation. It does not identify the handset's
stock bootloader binary or prove it was built from this repository.

## Source trace

These links pin the older MSM8953 reference to commit
97e15454b9aac5b48ba8bc106db66035c14106c9.

1. [target_init](https://github.com/msm8953-mainline/lk2nd/blob/97e15454b9aac5b48ba8bc106db66035c14106c9/target/msm8953/init.c#L466)
   opens the RPM SMD channel when SMD_SUPPORT is enabled.
2. [target_ldo_ctrl](https://github.com/msm8953-mainline/lk2nd/blob/97e15454b9aac5b48ba8bc106db66035c14106c9/target/msm8953/target_display.c#L384)
   selects LDO3, LDO6 and SMPS3. The generic code adds LDO17 for non-QRD
   hardware. Its absence in the capture does not establish Vince's board
   branch because the stock implementation has not been identified.
3. [regulator_enable](https://github.com/msm8953-mainline/lk2nd/blob/97e15454b9aac5b48ba8bc106db66035c14106c9/target/msm8953/regulator.c#L106)
   sends three scalar entries per selected resource. All nine values match
   the photo. [The generated report](report.txt) lists the comparison.
4. [rpm_smd_send_data](https://github.com/msm8953-mainline/lk2nd/blob/97e15454b9aac5b48ba8bc106db66035c14106c9/platform/msm_shared/rpm-smd.c#L52)
   increments a zero-initialized message ID, selects active set 0, copies
   the request and waits for a response. Its 76-byte send for 64 declared
   bytes matches GPU36. The response decoder here is less strict than
   GPU36's msg# validation.
5. [Display shutdown](https://github.com/msm8953-mainline/lk2nd/blob/97e15454b9aac5b48ba8bc106db66035c14106c9/target/msm8953/target_display.c#L401)
   explicitly preserves LDO3, LDO6 and SMPS3 because other subsystems share
   them. It can disable LDO17.
6. [target_uninit](https://github.com/msm8953-mainline/lk2nd/blob/97e15454b9aac5b48ba8bc106db66035c14106c9/target/msm8953/init.c#L610)
   calls rpm_smd_uninit. That function calls
   [smd_uninit](https://github.com/msm8953-mainline/lk2nd/blob/97e15454b9aac5b48ba8bc106db66035c14106c9/platform/msm_shared/smd.c#L164),
   which changes channel state, not regulator votes.

The maintained msm8916-mainline/lk2nd tree was also inspected at commit
de1b35f4bf19b2ea47339fa30e2fd54ca4d0cfca. Its MSM8953 regulator table retains
these values. The older reference repository describes itself as unmaintained.
Use the pinned older source to reproduce the specific trace here.

## What this establishes for SMPA2

The inspected MSM8953 target regulator table supports LDOA3, LDOA6,
LDOA17 and SMPA3. It has no SMPA2 entry. Searches of the MSM8953 target
and platform sources found no SMPA2 request. This scopes the negative
result to that public source. It does not exclude vendor-specific code,
earlier boot stages, firmware defaults or requests from other processors.

Closing or reopening the SMD channel cannot be interpreted as resetting
the application processor's RPM requests to zero. The three display
requests explain all 288 residual TX bytes. They provide no record of
the active or sleep CX level or floor.

The postmarketOS v6.11.1-r0 rpmpd driver examined in GPU38 initializes
software bookkeeping, then establishes its own requests. Before
synchronization, it requests max_state minus one in its aggregation
function. It does not query the inherited baseline. Copying that policy
would implement a new takeover strategy with new power writes. It would
not recover the original state.

The exact inherited SMPA2 state remains unresolved. An authoritative
per-set AP request record, a verified stock boot source, or a deliberate
takeover design is required to settle the next power transition. No
phone image was built for this investigation and no phone operations
were performed.

## Reproduce

trace.py verifies five source SHA-256 values, extracts the enabled
regulator entries and checks them against the visible GPU37 values and
request order. It does not execute downloaded source.

From work/vince-gpu in WSL

```sh
set -eo pipefail
ref=$(mktemp -d)
commit=97e15454b9aac5b48ba8bc106db66035c14106c9
curl -fsSL "https://codeload.github.com/msm8953-mainline/lk2nd/tar.gz/$commit" -o "$ref/lk.tar.gz"
tar -xzf "$ref/lk.tar.gz" -C "$ref"
python3 gpu39/trace.py "$ref/lk2nd-$commit" | diff -u gpu39/report.txt -
```
