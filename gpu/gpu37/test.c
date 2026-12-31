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
#define VINCE37_TEST
#include "snapshot.h"

/* GPU37 handset values. Trailing words and ACK order are synthetic. */
static void setup37(void)
{
    const unsigned ma[]={17,100,19};
    const unsigned uv[]={925000,1800000,1225000};
    for (unsigned i=0;i<3;i++) {
        unsigned t[24]={76,0,0,0,0,0x716572,56,i+1,0,
                        i==2?0x61706d73:0x616f646c,i==1?6:3,36,
                        0x6e657773,4,1,0x7675,4,uv[i],0x616d,4,ma[i],
                        0x6c766c76,4,9999};
        unsigned a[10]={20,0,0,0,0,0x716572,12,0x2367736d,4,3-i};
        memcpy(tx+24*i,t,sizeof(t));
        memcpy(rx+10*i,a,sizeof(a));
    }
}
static void run37(unsigned m,const char *message,unsigned count)
{
    reads=fifo_reads=clock_ms=0;
    mode=m;
    gpu37_snapshot();
    assert(fifo_reads==count && clock_ms>=45000);
    assert(strstr(screen[1],message));
    assert(strstr(screen[11],"Read only"));
    for (unsigned i=2;i<11;i++) {
        assert(!strstr(screen[i],"9999"));
        if (strstr(screen[1],"Stopped")) assert(strspn(screen[i]," ")==62);
    }
}
int main(void)
{
    setup37();
    run37(0,"3 ACKs",204);
    assert(strstr(screen[2],"LDOA3") && strstr(screen[2],"swen enable"));
    assert(strstr(screen[3],"925000") && strstr(screen[3],"uv voltage uV"));
    assert(strstr(screen[6],"LDOA6") && strstr(screen[6],"1800000"));
    assert(strstr(screen[9],"SMPA3") && strstr(screen[9],"1225000"));
    assert(strstr(screen[4],"17      ma load mA"));
    assert(strstr(screen[7],"100      ma load mA"));
    assert(strstr(screen[10],"19      ma load mA"));
    for (unsigned i=2;i<=8;i+=3)
        assert(strstr(screen[i],"1      swen enable"));
    tx[18]=0xff000001;
    tx[20]=~0u;
    run37(0,"3 ACKs",204);
    assert(strstr(screen[4],"ff000001  4294967295      unknown"));
    run37(4,"FIFO changed",204);
    run37(5,"Unexpected flags",0);
    run37(6,"Unexpected flags",102);
    run37(7,"Queue not empty",0);
    run37(9,"Unexpected cursors",0);
#define BAD37(slot,value,error) do { setup37(); slot=value; run37(0,error,204); } while (0)
    BAD37(tx[66],0x7675,"Duplicate key");
    BAD37(tx[11],48,"RPM length");
    BAD37(tx[10],2,"request changed");
    BAD37(tx[8],1,"request changed");
    BAD37(tx[57],0x616f646c,"request changed");
    BAD37(tx[16],~3u,"Invalid KVP");
    BAD37(rx[29],2,"Duplicate ACK");
    BAD37(rx[29],5,"Unmatched ACK");
    BAD37(rx[27],0x727265,"Invalid ACK");
    puts("GPU37 nine scalar values, unknown keys, ignored trailers and failure stops passed");
}
