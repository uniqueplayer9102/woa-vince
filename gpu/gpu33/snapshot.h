// SPDX-License-Identifier: GPL-2.0+
#include "smem32.h"
extern void vince_mark(unsigned int row, const char *s);
static v32u v33_hw(v32u addr)
{
    return readl((void *)(unsigned long)addr);
}

/* vince_mark only paints the supplied characters. Clear stale suffixes. */
static void v33_line(unsigned row, char *line)
{
    size_t n = strlen(line);
    memset(line+n, ' ', 62-n);
    line[62] = 0;
    vince_mark(row,line);
}
#define SHOW33(row,...) do { snprintf(line,sizeof(line),__VA_ARGS__); v33_line(row,line); } while (0)
static void gpu33_snapshot(void)
{
    struct v32_report first={0}, last={0}, cur;
    unsigned long start, ms=0, first_ms=0, last_ms=0;
    unsigned states=0, moves=0, busy=0, count=0, txmask=0, rxmask=0;
    const char *err=NULL;
    char line[63];
    SHOW33(0,"GPU33 | RPM channel watch | read only");
    for (unsigned i=1;i<12;i++) SHOW33(i,"%s","");
    SHOW33(1,"Reading SMEM metadata");
    start=get_timer(0);
    for (unsigned i=0;i<=300;i++) {
        unsigned long now=get_timer(start);
        if (now<i*100UL) mdelay(i*100UL-now);
        err=v32_scan(v33_hw,&cur);
        if (err) break;
        if (!i) first=cur;
        /* Do not combine observations from different channel layouts. */
        if (memcmp(&first,&cur,offsetof(struct v32_report,tx))) {
            err="Channel metadata changed";
            break;
        }
        ms=get_timer(start);
        if (i && (cur.tx.state!=last.tx.state || cur.rx.state!=last.rx.state)) {
            if (!states++) first_ms=ms;
            last_ms=ms;
        }
        if (i && (cur.tx.head!=last.tx.head || cur.tx.tail!=last.tx.tail ||
                  cur.rx.head!=last.rx.head || cur.rx.tail!=last.rx.tail)) moves++;
        if (cur.tx.head!=cur.tx.tail || cur.rx.head!=cur.rx.tail) busy++;
        txmask |= 1u<<cur.tx.state;
        rxmask |= 1u<<cur.rx.state;
        last=cur;
        count++;
        if (!(i%10)) SHOW33(1,"Watching %lu ms / 30000   TX %u RX %u",ms,cur.tx.state,cur.rx.state);
    }
    SHOW33(1,"Valid samples %u   last valid at %lu ms",count,ms);
    if (count) {
        SHOW33(2,"Table %u CID %u flags %x refs %u",first.table,first.cid,first.flags,first.refs);
        SHOW33(3,"Initial TX %u RX %u   Final TX %u RX %u",first.tx.state,first.rx.state,last.tx.state,last.rx.state);
        SHOW33(4,"State masks TX %02x RX %02x   changes %u",txmask,rxmask,states);
        if (states) SHOW33(5,"First change %lu ms   last %lu ms",first_ms,last_ms);
        else SHOW33(5,"No state transition observed");
        SHOW33(6,"TX head/tail %u/%u to %u/%u",first.tx.head,first.tx.tail,last.tx.head,last.tx.tail);
        SHOW33(7,"RX head/tail %u/%u to %u/%u",first.rx.head,first.rx.tail,last.rx.head,last.rx.tail);
        SHOW33(8,"Cursor changes %u   nonempty samples %u",moves,busy);
    }
    SHOW33(9,"Result: %s",err ? err : "Watch complete");
    SHOW33(10,"0 closed   2 opened   4 closing   No votes sent");
    SHOW33(11,"Photo now | GPU29 WinPE in 30 seconds");
    mdelay(30000);
}
#undef SHOW33
