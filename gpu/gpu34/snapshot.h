// SPDX-License-Identifier: GPL-2.0+
#include "smem32.h"
extern void vince_mark(unsigned int row, const char *s);
static v32u v34_hw(v32u addr)
{
    return readl((void *)(unsigned long)addr);
}

/* The two 44-byte word halves start with state followed by eight flags.
 * Require the exact allocation observed on Vince before reading flags. */
static const char *v34_sample(struct v32_report *r, unsigned flags[2])
{
    struct v32_report after;
    const char *err=v32_scan(v34_hw,r);
    if (err) return err;
    if (r->table!=13 || r->cid!=4 || r->flags!=0x20f || r->refs!=1 ||
        r->info.addr!=V32_AUX || r->info.size!=88 ||
        r->fifo.addr!=V32_AUX+0x800 || r->fifo.size!=2048)
        return "Unexpected RPM allocation";
    for (unsigned i=0;i<2;i++) {
        flags[i]=0;
        for (unsigned j=0;j<8;j++) {
            unsigned value=v34_hw(r->info.addr+44*i+4*(j+1));
            if (value>1) return "Nonbinary flag";
            flags[i]|=value<<j;
        }
    }
    err=v32_scan(v34_hw,&after);
    if (err) return err;
    if (memcmp(r,&after,sizeof(after))) return "Changed during read";
    if (r->tx.state!=0 || r->rx.state!=4) return "State differs from GPU33";
    if (r->tx.head!=r->tx.tail || r->rx.head!=r->rx.tail)
        return "Queue not empty";
    return NULL;
}

static void v34_line(unsigned row, char *line)
{
    size_t n=strlen(line);
    memset(line+n,' ',62-n);
    line[62]=0;
    vince_mark(row,line);
}
#define SHOW34(row,...) do { snprintf(line,sizeof(line),__VA_ARGS__); v34_line(row,line); } while (0)
static void gpu34_snapshot(void)
{
    struct v32_report baseline={0}, cur;
    unsigned initial[2]={0}, last[2]={0}, changed[2]={0};
    unsigned count=0, updates=0;
    char line[63];
    const char *err=NULL;
    SHOW34(0,"GPU34 | RPM handshake flags | read only");
    for (unsigned i=1;i<12;i++) SHOW34(i,"%s","");
    SHOW34(1,"Checking closed TX / closing RX for 5 seconds");
    for (unsigned i=0;i<=20;i++) {
        unsigned pair[2];
        if (i) mdelay(250);
        err=v34_sample(&cur,pair);
        if (err) break;
        if (i && memcmp(&baseline,&cur,sizeof(cur))) {
            err="Metadata or cursors moved";
            break;
        }
        if (!i) baseline=cur;
        if (i && (last[0]!=pair[0] || last[1]!=pair[1])) updates++;
        for (unsigned side=0;side<2;side++) {
            if (!i) initial[side]=pair[side];
            changed[side]|=initial[side]^pair[side];
            last[side]=pair[side];
        }
        count++;
    }
    SHOW34(1,"Valid %u/21   flag changes %u",count,updates);
    SHOW34(2,"Result: %s",err ? err : "Watch complete");
    if (count) {
        SHOW34(3,"TX %u head/tail %u/%u   RX %u head/tail %u/%u",
               baseline.tx.state,baseline.tx.head,baseline.tx.tail,
               baseline.rx.state,baseline.rx.head,baseline.rx.tail);
        SHOW34(4,"TX flags %02x to %02x   changed bits %02x",initial[0],last[0],changed[0]);
        SHOW34(5,"RX flags %02x to %02x   changed bits %02x",initial[1],last[1],changed[1]);
        SHOW34(6,"Last valid       STATE  HEAD  TAIL  BLOCK");
        for (unsigned i=0;i<2;i++)
            SHOW34(7+i,"%s                 %u     %u     %u     %u",i?"RX":"TX",
                   (last[i]>>6)&1,(last[i]>>4)&1,(last[i]>>5)&1,last[i]>>7);
    }
    SHOW34(9,"Ownership unverified | No channel writes");
    SHOW34(10,"No notification sent | No power requests");
    SHOW34(11,"Photo now | GPU29 WinPE in 45 seconds");
    mdelay(45000);
}
#undef SHOW34
