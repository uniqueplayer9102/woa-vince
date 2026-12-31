// SPDX-License-Identifier: GPL-2.0+
#include "smem32.h"
extern void vince_mark(unsigned int row, const char *s);
static v32u v32_hw(v32u addr)
{
    return readl((void *)(unsigned long)addr);
}
static void gpu32_snapshot(void)
{
    struct v32_report a,b;
    const char *err;
    char line[63];
    vince_mark(0,"GPU32 | RPM over SMD | read only");
    vince_mark(1,"Checking SMEM header and channel metadata");
    err = v32_scan(v32_hw,&a);
    if (!err) {
        mdelay(100);
        err = v32_scan(v32_hw,&b);
        if (!err && memcmp(&a,&b,sizeof(a))) err = "Changed during sampling";
    }
#define V32_SHOW(row,...) do { snprintf(line,sizeof(line),__VA_ARGS__); vince_mark(row,line); } while (0)
    V32_SHOW(1,"SMEM %08x   initialized %x",a.version,a.initialized);
    V32_SHOW(2,"rpm_requests   table %u   cid %u",a.table,a.cid);
    V32_SHOW(3,"Flags %08x   references %u",a.flags,a.refs);
    V32_SHOW(4,"Info %08x   bytes %u",a.info.addr,a.info.size);
    V32_SHOW(5,"FIFO %08x   bytes per side %u",a.fifo.addr,a.fifo.size/2);
    V32_SHOW(6,"TX state %u   head %u   tail %u",a.tx.state,a.tx.head,a.tx.tail);
    V32_SHOW(7,"RX state %u   head %u   tail %u",a.rx.state,a.rx.head,a.rx.tail);
    V32_SHOW(8,"Result: %s",err ? err : "Two matching snapshots");
    vince_mark(9,"No channel open, no votes sent");
    vince_mark(10,"GPU29 WinPE in 30 seconds");
#undef V32_SHOW
    mdelay(30000);
}
