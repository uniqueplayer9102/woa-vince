// SPDX-License-Identifier: GPL-2.0+
#include "../gpu32/fixture.h"
static unsigned flag_reads;
static unsigned readl(void *p)
{
    unsigned addr=(unsigned)(uintptr_t)p;
    unsigned value=fixture_read(p);
    if (addr>=V32_AUX && addr<V32_AUX+88) {
        unsigned offset=(addr-V32_AUX)%44;
        if (offset>=4 && offset<=32) {
            flag_reads++;
            if (mode==5 && offset==32) return 2;
            unsigned flags=addr<V32_AUX+44 ? 0x80 : 0x40;
            if (mode==8 && addr>=V32_AUX+44) flags=0xe7;
            if (mode==4 && clock_ms==250) flags^=0x50;
            return (flags>>(offset/4-1))&1;
        }
        if (mode==6 && offset==40 && addr<V32_AUX+44 && flag_reads) return 292;
        if (mode==7 && offset==40 && addr<V32_AUX+44) return 292;
    }
    return value;
}
#include "snapshot.h"
#include "handshake.h"

static void test_handshake(void)
{
    struct link initial={.epoch=1,.tx=0,.rx=4,.tx_head=288,.rx_tail=120};
    struct link l=initial;
    assert(!begin(&l,0) && !l.signals);
    l.tx_flags=0x80;
    l.rx_flags=0xe7;
    assert(!begin(&l,1) && !l.signals && l.tx_head==288 && l.rx_tail==120);
    assert(l.tx_flags==0x80 && l.rx_flags==0xe7 && l.phase==IDLE);
    for (unsigned mask=1;mask<=255;mask++) {
        l=initial;
        l.tx_flags=mask;
        assert(begin(&l,1)==(mask==128));
        l=initial;
        l.rx_flags=mask;
        assert(begin(&l,1)==(mask==128));
    }
    for (unsigned reply=0;reply<=6;reply++) {
        l=initial;
        assert(begin(&l,1) && l.tx==1 && l.signals==1);
        assert(!l.tx_head && !l.rx_tail && l.tx_flags==64);
        assert(!begin(&l,1));
        observe(&l,1,reply,1,100);
        if (reply==2) {
            assert(l.phase==OPEN && l.tx==2 && l.tx_flags==0x47);
            observe(&l,1,2,1,110);
            assert(l.phase==WAIT_CLOSE && l.tx==0 && l.signals==3);
            observe(&l,1,4,1,200);
            assert(l.phase==CLOSED && !l.tx_flags);
        } else {
            observe(&l,1,reply,0,1000);
            assert(l.phase==UNCERTAIN && l.signals==1);
        }
    }
    l=initial;
    assert(begin(&l,1));
    observe(&l,1,1,1,10);
    observe(&l,1,2,1,20);
    assert(l.phase==OPEN && l.signals==2);
    observe(&l,1,2,0,1020);
    assert(l.phase==UNCERTAIN && l.signals==2);
    l=initial;
    assert(begin(&l,1));
    observe(&l,2,2,1,10);
    assert(l.phase==UNCERTAIN && l.signals==1);
    l=initial;
    assert(begin(&l,1));
    observe(&l,1,2,1,10);
    observe(&l,1,2,1,20);
    observe(&l,1,4,0,1020);
    assert(l.phase==UNCERTAIN && l.signals==3);
}

int main(void)
{
    for (mode=0;mode<9;mode++) {
        reads=clock_ms=flag_reads=0;
        gpu34_snapshot();
        if (mode==0 || mode==4 || mode==8) {
            assert(clock_ms==50000 && flag_reads==21*16);
            assert(strstr(screen[2],"Watch complete"));
            assert(strstr(screen[4],"80 to 80") && strstr(screen[5],mode==8?"e7 to e7":"40 to 40"));
            assert(strstr(screen[4],mode==4?"changed bits 50":"changed bits 00"));
            assert(strstr(screen[1],mode==4?"changes 2":"changes 0"));
            if (mode==8) {
                assert(strstr(screen[5],"changed bits 00"));
                assert(strstr(screen[7],"0     0     0     1"));
                assert(strstr(screen[8],"1     0     1     1"));
            }
        } else {
            const char *errors[]={"","State differs","Unexpected RPM","Unsupported heap",
                                  "","Nonbinary","Changed during read","Queue not empty"};
            assert(strstr(screen[2],errors[mode]));
            if (mode==3) assert(!flag_reads && !strstr(screen[7],"TX"));
        }
        assert(strstr(screen[9],"Ownership unverified"));
    }
    test_handshake();
    puts("GPU34 flag replay and isolated handshake simulation passed");
}
