// SPDX-License-Identifier: GPL-2.0+
#include "../gpu32/fixture.h"
static unsigned tx[72],rx[30],fifo_reads;
static unsigned readl(void *p)
{
    unsigned a=(unsigned)(uintptr_t)p;
    if (a>=V32_AUX+0x800 && a<V32_AUX+0x1000) {
        unsigned off=a-V32_AUX-0x800;
        assert(!(off&3) && (off<288 || (off>=1024 && off<1144)));
        fifo_reads++;
        if (off>=1024) return rx[(off-1024)/4];
        return tx[off/4]^(mode==4 && clock_ms && off==284);
    }
    unsigned val=fixture_read(p);
    if (a>=V32_AUX && a<V32_AUX+88) {
        unsigned off=(a-V32_AUX)%44;
        if (off>=4 && off<=32) {
            unsigned f=a<V32_AUX+44?0x80:0xe7;
            if (mode==5 || (mode==6 && fifo_reads)) f^=1;
            return (f>>(off/4-1))&1;
        }
        if (mode==7 && a==V32_AUX+40) return 292;
        if (mode==8 && a==V32_AUX+44) return 2;
        if (mode==9 && (off==36 || off==40)) return 0;
    }
    return val;
}
#include "snapshot.h"

static void init36(unsigned extra)
{
    memset(tx,0,sizeof(tx));
    memset(rx,0,sizeof(rx));
    unsigned pos=0;
    for (unsigned i=0;i<3;i++) {
        unsigned *t=tx+pos,*a=rx+10*i;
        unsigned keys=3+i-extra;
        t[0]=28+12*(keys+extra);
        t[5]=a[5]=0x716572;
        t[6]=20+12*keys;
        t[7]=i+1;
        t[9]=0x617862;
        t[10]=i;
        t[11]=12*keys;
        for (unsigned j=0;j<keys;j++) {
            t[12+3*j]=j+1;
            t[13+3*j]=4;
        }
        pos+=5+t[0]/4;
        a[0]=20;
        a[6]=12;
        a[7]=0x2367736d;
        a[8]=4;
        a[9]=3-i;
    }
    assert(pos==72);
}

static void run36(unsigned m,const char *expect,unsigned count)
{
    reads=fifo_reads=clock_ms=0;
    mode=m;
    gpu36_snapshot();
    assert(strstr(screen[1],expect));
    assert(fifo_reads==count && clock_ms>=45000);
}
int main(void)
{
    init36(0);
    run36(0,"Strict v0",204);
    assert(strstr(screen[2],"ACK matches 3"));
    run36(3,"Unsupported",0);
    run36(4,"FIFO changed",204);
    run36(5,"Unexpected flags",0);
    run36(6,"Unexpected flags",102);
    run36(7,"Queue not empty",0);
    run36(8,"State differs",0);
    run36(9,"Unexpected cursors",0);
    init36(1);
    run36(0,"extra 12",204);
    assert(strstr(screen[2],"+12 frames 3"));
    /* Reproduce the visible handset fields. Keys and ACK order are synthetic. */
    unsigned sample[24];
    memcpy(sample,tx+21,sizeof(sample));
    for (unsigned i=0;i<3;i++) {
        unsigned *t=tx+24*i;
        memcpy(t,sample,sizeof(sample));
        t[7]=i+1;
        t[9]=i==2?0x61706d73:0x616f646c;
        t[10]=i==1?6:3;
    }
    run36(0,"extra 12",204);
    assert(strstr(screen[2],"ACK matches 3   +12 frames 3"));
    assert(strstr(screen[4],"00000001 616f646c 00000003 0   76/64   3   1"));
    assert(strstr(screen[5],"00000002 616f646c 00000006 0   76/64   3   1"));
    assert(strstr(screen[6],"00000003 61706d73 00000003 0   76/64   3   1"));
    struct result36 r={0};
    for (unsigned n=1;n<5;n++) assert(frames36(tx,n,0,&r));
#define BAD36(slot,value,error) do { init36(0); slot=value; run36(0,error,204); } while (0)
    BAD36(tx[0],~3u,"SMD length");
    BAD36(tx[0],65,"SMD length");
    BAD36(tx[1],1,"reserved");
    BAD36(tx[5],1,"Unknown RPM");
    BAD36(tx[6],~3u,"RPM length");
    BAD36(tx[7],0,"Request fields");
    BAD36(tx[7],2,"Duplicate ID");
    BAD36(tx[13],~3u,"Invalid KVP");
    BAD36(rx[7],0x727265,"Invalid ACK");
    BAD36(rx[9],4,"Unmatched ACK");
    BAD36(rx[9],2,"Duplicate ACK");
    BAD36(rx[20],16,"Invalid ACK");
    puts("GPU36 strict, trailing, malformed, stale and changing snapshots passed");
}
