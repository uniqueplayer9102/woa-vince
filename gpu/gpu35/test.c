// SPDX-License-Identifier: GPL-2.0+
#include "../gpu32/fixture.h"
#define GPU35_TEST
#define mb() ((void)0)
enum fault { NORMAL, CORE, IRQ, BAD_ALLOC, STALE, BUSY, TOMBSTONE, OPEN_TIMEOUT,
             ACK_TIMEOUT, CLOSE_TIMEOUT, DATA, LOST, WRONG, RESET, DIRECT, HANDSET };
static enum fault fault;
static unsigned info[22],writes,signals,cpus,read_count;
static int local35(void) { return fault!=IRQ; }
static int cpu35(unsigned id)
{
    unsigned i=cpus++%8;
    assert(id==i/4*256+i%4);
    return fault==CORE && i==5?-1:(i?1:0);
}
static unsigned readl(void *p)
{
    unsigned addr=(unsigned)(uintptr_t)p;
    assert(++read_count<100000);
    if (addr>=V32_AUX && addr<V32_AUX+88) {
        assert(!(addr&3));
        /* The photo gives total delay only. Model one ms per signal. */
        if (fault==HANDSET && signals && clock_ms==1000+signals && info[7]) {
            info[7]=0;
            info[11]=signals==3?4:2;
            info[9]=info[21]=0;
            if (signals==3) info[18]=1;
        }
        if (fault==STALE && clock_ms==500 && addr==V32_AUX+28) return 1;
        if (signals==1 && info[11]==1 && clock_ms>=1002) {
            info[11]=2;
            info[9]=info[21]=0;
            info[7]=0;
        }
        return info[(addr-V32_AUX)/4];
    }
    if (fault==BAD_ALLOC && addr==V32_MAIN+0x301c) return 2;
    return fixture_read(p);
}
static void writel(unsigned val,void *p)
{
    unsigned addr=(unsigned)(uintptr_t)p;
    assert(clock_ms>=1000 && cpus==16 && ++writes<=32);
    if (addr==0x0b011008) {
        assert(val==1 && signals<3 && info[7]==1 && !info[10] && !info[20]);
        signals++;
        assert(info[0]==signals%3);
        if (fault==HANDSET) return;
        if (signals==1) {
            assert(info[18] && info[17] && !info[8]);
            if (fault==OPEN_TIMEOUT) return;
            if (fault==RESET) { info[11]=5; return; }
            info[11]=1;
            if (fault==DIRECT || fault==WRONG) {
                info[7]=0;
                info[11]=2;
                if (fault!=WRONG) info[9]=info[21]=0;
            }
        } else if (signals==2) {
            assert(info[1] && info[2] && info[3] && info[11]==2);
            if (fault==DATA) info[21]=4;
            if (fault==LOST) info[0]=4;
            if (fault!=ACK_TIMEOUT) info[7]=0;
        } else {
            assert(!info[17] && !info[18] && !info[1] && !info[2] && !info[3]);
            if (fault!=CLOSE_TIMEOUT) { info[11]=4; info[7]=0; info[18]=1; }
        }
        return;
    }
    assert(addr>=V32_AUX && addr<V32_AUX+88 && !(addr&3));
    unsigned off=addr-V32_AUX;
    switch (off) {
    case 0: case 4: case 8: case 12: case 28: case 32: case 40: case 80: break;
    case 68: case 72: assert(info[0]==2 && info[11]==2 && !val); break;
    default: assert(0);
    }
    info[off/4]=val;
}
#include "snapshot.h"
static void setup(enum fault f)
{
    fault=f;
    clock_ms=reads=read_count=signals=writes=cpus=0;
    memset(info,0,sizeof(info));
    info[8]=1;
    info[9]=info[10]=288;
    info[11]=4;
    info[12]=info[13]=info[14]=info[17]=info[18]=info[19]=1;
    info[20]=info[21]=120;
    if (f==BUSY) info[21]=124;
    if (f==TOMBSTONE) info[17]=0;
}
int main(void)
{
    for (enum fault f=NORMAL;f<=DIRECT;f++) {
        setup(f);
        struct trace35 t={0};
        const char *err=run35(&t);
        assert(t.signals==signals && t.elapsed<=3000);
        if (f==NORMAL || f==DIRECT) {
            assert(!err && signals==3 && !info[0] && info[11]==4 && info[8]);
        } else {
            assert(err);
            if (f<=TOMBSTONE) assert(!writes);
            else if (f==CLOSE_TIMEOUT) assert(signals==3);
            else if (f==ACK_TIMEOUT || f==DATA || f==LOST) assert(signals==2);
            else assert(signals==1);
        }
    }
    for (unsigned side=0;side<2;side++)
        for (unsigned flag=0;flag<8;flag++) {
            setup(NORMAL);
            info[11*side+1+flag]^=1;
            struct trace35 t={0};
            assert(run35(&t) && writes==0);
        }
    setup(HANDSET);
    gpu35_snapshot();
    assert(strstr(screen[1],"Open and close acknowledged"));
    assert(strstr(screen[2],"Checks 5/5   CPU mismatch mask 00"));
    assert(strstr(screen[3],"Initial flags TX 80 RX e7"));
    assert(strstr(screen[4],"Signals 3   poll delay 3 ms"));
    assert(strstr(screen[5],"Peer state mask 14   last 4"));
    assert(strstr(screen[6],"TX state 0 pending 0 head/tail 0/0"));
    assert(strstr(screen[7],"RX state 4 pending 1 head/tail 0/0"));
    setup(NORMAL);
    gpu35_snapshot();
    assert(!writes && strstr(screen[1],"Already attempted"));
    puts("GPU35 ownership gates, RPM control-only handshake and failure stops passed");
}
