// SPDX-License-Identifier: GPL-2.0+
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <assert.h>
#include "smem32.h"
static unsigned long clock_ms;
static unsigned mode, reads;
static char screen[12][63];
static inline unsigned long get_timer(unsigned long base) { return clock_ms-base; }
static void mdelay(unsigned long ms) { clock_ms+=ms; }
static void vince_mark(unsigned row,const char *s)
{
    assert(row<12 && strlen(s)==62);
    strcpy(screen[row],s);
}
static unsigned fixture_read(void *p)
{
    unsigned addr=(unsigned)(uintptr_t)p;
    assert(++reads<100000);
    assert(!(addr&3));
    if (addr>=V32_AUX && addr<V32_AUX+88) {
        switch (addr-V32_AUX) {
        case 36: return 288;
        case 40: return mode==1 && clock_ms==10000 ? 292 : 288;
        case 44: return mode==1 && clock_ms>=500 && clock_ms<30000 ? 0 : 4;
        case 80: case 84: return 120;
        default: return 0;
        }
    }
    assert(addr>=V32_MAIN && addr<V32_MAIN+0x100000);
    switch (addr-V32_MAIN) {
    case 92: return mode==3 ? 0xc0000 : 0xb0000;
    case 192: case 208+16*13: case 208+16*18: case 208+16*342: return 1;
    case 212+16*13: return 0x3000;
    case 216+16*13: case 212+16*342: case 216+16*342: return 2048;
    case 216+16*18: return 88;
    case 220+16*18: case 220+16*342: return V32_AUX;
    case 0x3000: return 0x5f6d7072;
    case 0x3004: return 0x75716572;
    case 0x3008: return 0x73747365;
    case 0x3014: return 4;
    case 0x3018: return 0x20f;
    case 0x301c: return mode==2 && clock_ms>=300 ? 2 : 1;
    default: return 0;
    }
}
