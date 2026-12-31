# GPU32 SMD word FIFO model

The model represents one packet direction in an ordinary byte array. Use a separate ring per direction. The array size is the capacity of one half of the SMD FIFO allocation. It must be a power of two of at least 32 bytes. Offsets are byte positions and require four-byte alignment. The caller supplies the actual backing array size and keeps all buffers disjoint.

```c
#include "smd_ring.h"
uint8_t bytes[256];
struct smd_ring tx = {bytes, sizeof bytes, 0, 0};
```

Call `smd_push(&tx, src, length)` for a nonempty payload whose length is divisible by four. The model writes a 20-byte header with a little-endian length and four zero words. One word remains free to distinguish full from empty. Call `smd_pop(&tx, dst, sizeof dst, &received)` to read a whole payload. Reserved header words are ignored on input. Both functions return zero for success. Failures preserve offsets, output and ring bytes. An empty or partial frame returns SMD_INCOMPLETE. A malformed length returns SMD_CORRUPT and requires the caller to stop processing that stream. A small destination returns SMD_SHORT.

This is an offline simulation. It has no shared-memory mapping, channel negotiation, interrupt signalling, synchronization or regulator operations. For deterministic tests the receiver waits for the entire packet before consuming any bytes. Linux may consume the header earlier. The model rejects zero-length payloads for the RPM application.

[Linux v6.16 qcom_smd.c](https://github.com/torvalds/linux/blob/v6.16/drivers/rpmsg/qcom_smd.c) describes the packet header, direction sizes, modulo arithmetic, word alignment and send framing.

From this directory run the following on Linux.

```sh
cc -std=c11 -Wall -Wextra -Werror -pedantic -fsanitize=address,undefined test.c -o /tmp/vince32-ring-test
/tmp/vince32-ring-test
```

The tests check every aligned start and fitting word payload length for capacities from 32 to 1024, header and payload wraps, FIFO ordering, backpressure, malformed and partial frames, and invalid ring geometry.
