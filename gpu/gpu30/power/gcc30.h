/* SPDX-License-Identifier: MIT
 * MSM8953 GCC snapshot only. No power control or GPU access here.
 */
#ifndef VINCE_GCC30_H
#define VINCE_GCC30_H

/* Byte offsets from 0x01800000. */
static const unsigned int gcc30_offsets[9] = {
    0x5904c, 0x5901c, 0x5b00c, /* OXILI CX, GX, GX clamp */
    0x59020, 0x59028, 0x59034, /* GFX3D, AHB, BIMC GFX */
    0x59030, 0x59040, 0x59044  /* BIMC GPU, TIMER, AON */
};

/* Bit i flags a suspect sample. Zero does not prove bus access is safe.
 * Require both an enable request and CLK_OFF clear for every branch.
 * This is deliberately stricter than Linux's NOC FSM fallback.
 */
static inline unsigned int gcc30_blockers(const unsigned int sample[9])
{
    unsigned int i, mask = 0;

    for (i = 0; i < 2; ++i)
        if ((sample[i] & 0x80000001u) != 0x80000000u)
            mask |= 1u << i;
    if (sample[2] & 1u)
        mask |= 1u << 2;
    for (i = 3; i < 9; ++i)
        if ((sample[i] & 0x80000001u) != 1u)
            mask |= 1u << i;
    return mask;
}
#endif
