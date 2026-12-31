// SPDX-License-Identifier: GPL-2.0+
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include "smem32.h"
static v32u smem[0x100000/4], aux[0x8000/4], calls, nap, change;
static char screen[11][63];
static v32u mock(v32u addr)
{
    assert(!(addr & 3) && ++calls < 3000);
    if (addr>=V32_MAIN && addr-V32_MAIN<sizeof smem)
        return smem[(addr-V32_MAIN)/4];
    assert(addr>=V32_AUX && addr-V32_AUX<sizeof aux);
    /* No payload reads even on the normal path. */
    assert(addr < V32_AUX+0x400 || addr >= V32_AUX+0xc00);
    return aux[(addr-V32_AUX)/4];
}
#define readl(p) mock((v32u)(uintptr_t)(p))
static void mdelay(unsigned int ms)
{
    if (ms==100) {
        assert(!nap);
        if (change) aux[10]=4;
    } else assert(ms==30000);
    nap++;
}
void vince_mark(unsigned int row, const char *line)
{
    assert(row<11 && strlen(line)<63);
    strcpy(screen[row],line);
}
#include "snapshot.h"
static v32u *item(v32u id, v32u offset, v32u size, v32u base)
{
    v32u *p=smem+52+id*4;
    p[0]=1; p[1]=offset; p[2]=size; p[3]=base;
    return p;
}
static v32u *fixture(int alt)
{
    v32u *channel=smem+0x3000/4+8*63;
    memset(smem,0,sizeof smem);
    memset(aux,0,sizeof aux);
    calls=nap=change=0;
    smem[48]=1; smem[23]=0xb0000;
    item(alt?266:13,0x3000,2048,0);
    item((alt?138:14)+3,0,alt?40:88,V32_AUX|1);
    item((alt?202:338)+3,0x400,2048,V32_AUX);
    memcpy(channel,"rpm_requests",13);
    channel[5]=3; channel[6]=0x20f; channel[7]=1;
    aux[0]=2; aux[alt?5:11]=1;
    aux[alt?4:10]=12;
    return channel;
}
static void reject(const char *why)
{
    struct v32_report report;
    const char *err=v32_scan(mock,&report);
    assert(err && !strcmp(err,why));
}
/* Replay the first Vince report. Table slot and allocation offsets in
 * main SMEM are synthetic. Only the displayed metadata was observed. */
static void handset(void)
{
    v32u *channel=fixture(0);
    channel[5]=4;
    item(18,0,88,V32_AUX);
    item(342,0x800,2048,V32_AUX);
    aux[0]=0;
    aux[9]=aux[10]=288;
    aux[11]=4;
    aux[20]=aux[21]=120;
    gpu32_snapshot();
    assert(nap==2);
    assert(!strcmp(screen[1],"SMEM 000b0000   initialized 1"));
    assert(!strcmp(screen[2],"rpm_requests   table 13   cid 4"));
    assert(!strcmp(screen[3],"Flags 0000020f   references 1"));
    assert(!strcmp(screen[4],"Info 00060000   bytes 88"));
    assert(!strcmp(screen[5],"FIFO 00060800   bytes per side 1024"));
    assert(!strcmp(screen[6],"TX state 0   head 288   tail 288"));
    assert(!strcmp(screen[7],"RX state 4   head 120   tail 120"));
    assert(!strcmp(screen[8],"Result: Two matching snapshots"));
}
int main(void)
{
    struct v32_report rep;
    handset();
    for (int alt=0; alt<2; alt++) {
        fixture(alt);
        assert(!v32_scan(mock,&rep));
        assert(rep.tx.state==2 && rep.rx.state==1 && rep.tx.head==12);
        assert(rep.table==(alt?266:13) && rep.cid==3);
        gpu32_snapshot();
        assert(nap==2 && strstr(screen[8],"Two matching"));
    }
    fixture(0); change=1; gpu32_snapshot();
    assert(strstr(screen[8],"Changed during sampling"));
    fixture(0); smem[48]=0; reject("SMEM header");
    fixture(0); smem[23]=12<<16; reject("Unsupported heap");
    fixture(0); item(13,0xfffffff0,2048,0); reject("Bad allocation table");
    fixture(0); item(13,0x3000,2048,0x80000000); reject("Bad allocation table");
    fixture(0)[6]=0x20e; reject("No packet channel");
    fixture(0)[3]=1; reject("No packet channel");
    fixture(0)[5]=64; reject("Unexpected CID");
    v32u *p=fixture(0); memcpy(p-8,p,32); reject("Duplicate channel");
    fixture(0); item(17,0,80,V32_AUX); reject("Bad info item");
    fixture(0); item(17,0x7ffc,88,V32_AUX); reject("Bad info item");
    fixture(0); item(17,0x3000,88,0); reject("Table overlap");
    fixture(0); item(341,0,2048,V32_AUX); reject("Item overlap");
    fixture(0); item(341,0x400,2044,V32_AUX); reject("Bad FIFO item");
    fixture(0); aux[11]=7; reject("Unknown state");
    fixture(0); aux[10]=1024; reject("Invalid cursor");
    fixture(0); aux[21]=1; reject("Unaligned cursor");
    puts("GPU32 SMEM and screen tests passed");
}
