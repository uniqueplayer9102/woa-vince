// SPDX-License-Identifier: GPL-2.0+
#include <assert.h>
#include <stdio.h>
#include <string.h>
static int reads, pauses;
static char screen[12][63];
static unsigned int readl(void *addr)
{
    static const unsigned long expected[] = {
        0x185904c,0x185901c,0x185b00c,0x1859020,0x1859028,
        0x1859034,0x1859030,0x1859040,0x1859044
    };
    assert(reads < 18 && (unsigned long)addr == expected[reads % 9]);
    return ++reads == 10 ? 0x80000000u : 0;
}
static void mdelay(unsigned long ms)
{
    assert(pauses < 2 && ms == (pauses ? 25000 : 100));
    assert(reads == (pauses ? 18 : 9));
    pauses++;
}
void vince_mark(unsigned int i, const char *s)
{
    assert(i < 12 && strlen(s) <= 62);
    strcpy(screen[i], s);
}
#include "power/gcc30.h"
#include "snapshot.h"
int main(void)
{
    gpu30_snapshot();
    assert(pauses == 2 && reads == 18);
    assert(strstr(screen[1],"00000000   80000000"));
    assert(strstr(screen[10],"1fb / 1fa   Changed 001"));
    for (int i=0;i<12;i++) {
        assert(screen[i][0]);
        puts(screen[i]);
    }
}
