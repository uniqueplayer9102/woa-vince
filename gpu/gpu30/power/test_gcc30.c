/* SPDX-License-Identifier: MIT */
#include <assert.h>
#include "gcc30.h"

int main(void)
{
    unsigned int v[9] = {0x80000000u, 0x80000000u, 0, 1, 1, 1, 1, 1, 1};
    unsigned int i, j;
    /* Both samples from the GPU30 handset photo, in gcc30_offsets order. */
    const unsigned int vince[9] = {
        0x00222801u, 0x08225801u, 0x00001101u,
        0x80004f00u, 0x80008000u, 0x80004110u,
        0x80000000u, 0x80000000u, 0x80000000u
    };
    assert(gcc30_blockers(vince) == 0x1ff);

    assert(gcc30_blockers(v) == 0);
    for (i = 0; i < 9; ++i) {
        unsigned int saved = v[i];
        assert(!(gcc30_offsets[i] & 3) && gcc30_offsets[i] < 0x80000);
        for (j = 0; j < i; ++j)
            assert(gcc30_offsets[i] != gcc30_offsets[j]);
        v[i] ^= 1;
        assert(gcc30_blockers(v) == (1u << i));
        v[i] = saved ^ 0x80000000u;
        assert(gcc30_blockers(v) == (i == 2 ? 0 : 1u << i));
        v[i] = saved | 0x40;
        assert(gcc30_blockers(v) == 0);
    }
    v[3] = 0xa0000001u; /* FSM says on, CLK_OFF says off */
    assert(gcc30_blockers(v) == 8);
    for (i = 0; i < 9; ++i)
        v[i] = 0;
    assert(gcc30_blockers(v) == 0x1fb);
    for (i = 0; i < 9; ++i)
        v[i] = ~0u;
    assert(gcc30_blockers(v) == 0x1ff);
    return 0;
}
