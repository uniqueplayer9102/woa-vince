// SPDX-License-Identifier: GPL-2.0+
#include "gcc30.h"
extern void vince_mark(unsigned int row, const char *s);

static void gpu30_snapshot(void)
{
    static const char *const names[] = {
        "CX      ", "GX      ", "CLAMP   ", "GFX3D   ", "AHB     ",
        "BIMC_GFX", "BIMC_GPU", "TIMER   ", "AON     "
    };
    unsigned int samples[2][9], changed = 0;
    char line[63];

    vince_mark(0, "GPU30 | GCC only | two samples 100 ms apart");
    for (unsigned int pass = 0; pass < 2; pass++) {
        for (unsigned int i = 0; i < 9; i++) {
            unsigned long addr = 0x01800000UL + gcc30_offsets[i];
            if (!pass) {
                snprintf(line, sizeof(line), "Reading GCC %08lx", addr);
                vince_mark(11, line);
            }
            samples[pass][i] = readl((void *)addr);
        }
        if (!pass)
            mdelay(100);
    }
    for (unsigned int i = 0; i < 9; i++) {
        if (samples[0][i] != samples[1][i])
            changed |= 1U << i;
        snprintf(line, sizeof(line), "%s +%05x   %08x   %08x",
                 names[i], gcc30_offsets[i], samples[0][i], samples[1][i]);
        vince_mark(i+1, line);
    }
    snprintf(line, sizeof(line), "Flags %03x / %03x   Changed %03x",
             gcc30_blockers(samples[0]), gcc30_blockers(samples[1]), changed);
    vince_mark(10, line);
    vince_mark(11, "No GPU access | GPU29 WinPE in 25 seconds");
    mdelay(25000);
}
