// SPDX-License-Identifier: GPL-2.0+
#include <assert.h>
#include <stdio.h>
#include <string.h>
static unsigned int calls, delays, values[9], delta;
static char rows[12][63];
static unsigned int readl(void *addr)
{
    static const unsigned long expected[] = {
        0x185904c,0x185901c,0x185b00c,0x1859000,0x1859004,0x1859020,
        0x185f018,0x185f01c,0x185f028
    };
    unsigned int i = calls % 9;
    assert(calls < 18 && (unsigned long)addr == expected[i]);
    ++calls;
    return values[i] ^ (calls == 18 ? delta : 0);
}
static void mdelay(unsigned long ms)
{
    assert(delays < 2 && ms == (delays ? 30000 : 100));
    assert(calls == (delays ? 18 : 9));
    delays++;
}
void vince_mark(unsigned int row, const char *line)
{
    assert(row < 12 && strlen(line)<=62);
    strcpy(rows[row],line);
}
#include "snapshot.h"
static void run(void)
{
    calls=delays=0;
    memset(rows,0,sizeof rows);
    gpu31_snapshot();
    assert(calls==18 && delays==2);
    for(int i=0;i<12;i++) assert(rows[i][0]);
}
int main(void)
{
    /* Both columns in the GPU31 handset report were identical. */
    const unsigned int vince[9] = {
        0x00222801, 0x08225801, 0x00001101,
        0x80000000, 0x00000000, 0x80004f00,
        0x00000000, 0x80000038, 0x00000000
    };
    memcpy(values, vince, sizeof values);
    run();
    assert(strstr(rows[8],"SW_CTRL  +5f01c   80000038   80000038"));
    assert(strstr(rows[10],"Root off  mux XO  HID 00  changed 000"));
    assert(strstr(rows[11],"Ready 0 BHS ack 0 Vref settled 0"));
    memset(values, 0, sizeof values);
    values[3]=0; values[4]=0x104; delta=0x16;
    run();
    assert(strstr(rows[10],"Root on  mux GPLL0  HID 04  changed 100"));
    assert(strstr(rows[11],"Ready 1 BHS ack 1 Vref settled 1"));
    values[3]=1; values[4]=0x71f;
    run();
    assert(strstr(rows[10],"Root updating  mux ?  HID 1f"));
    assert(!strcmp(gpu31_parent(0x600),"GPLL6/2"));
    puts("GPU31 mock reads and decoding PASS");
}
