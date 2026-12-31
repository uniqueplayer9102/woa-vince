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
/* Run once in single-threaded U-Boot before EFI. No RPM data packets.
 * The only outgoing notification is DT APCS mailbox bit zero. */
#ifndef GPU35_TEST
#include <linux/arm-smccc.h>
static int cpu35(unsigned id)
{
    struct arm_smccc_res result;
    arm_smccc_smc(0xc4000004UL,id,0,0,0,0,0,0,&result);
    return (int)result.a0;
}
static int local35(void)
{
    unsigned long mpidr,daif;
    asm volatile("mrs %0, mpidr_el1" : "=r"(mpidr));
    asm volatile("mrs %0, daif" : "=r"(daif));
    return !(mpidr & 0xff00ffffffUL) && (daif & 0xc0)==0xc0;
}
#endif
static unsigned cores35(void)
{
    unsigned mask=0;
    for (unsigned i=0;i<8;i++)
        if (cpu35((i/4)*256+i%4)!=(i?1:0)) mask|=1u<<i;
    return mask;
}
static unsigned word35(unsigned off)
{
    return v34_hw(V32_AUX+off);
}
static void put35(unsigned off,unsigned value)
{
    writel(value,(void *)(unsigned long)(V32_AUX+off));
}
static void state35(unsigned state)
{
    put35(4,state==2);
    put35(8,state==2);
    put35(12,state==2);
    put35(0,state);
    put35(28,1);
    mb();
    writel(1,(void *)0x0b011008UL);
    mb();
}
struct trace35 {
    unsigned cpus,checks,signals,seen,peer,elapsed;
    unsigned txflags,rxflags;
};
static const char *guard35(struct trace35 *t)
{
    struct v32_report r;
    unsigned flags[2];
    if (!local35()) return "CPU or interrupt guard";
    for (unsigned i=0;i<5;i++) {
        if (i) mdelay(250);
        if (i==0 || i==4) {
            t->cpus=cores35();
            if (t->cpus) return "PSCI affinity mismatch";
        }
        const char *err=v34_sample(&r,flags);
        if (err) return err;
        t->txflags=flags[0];
        t->rxflags=flags[1];
        if (r.version!=0xb0000 || r.tx.head!=288 || r.rx.head!=120 ||
            flags[0]!=0x80 || flags[1]!=0xe7) return "GPU34 baseline differs";
        t->checks++;
    }
    return local35()?NULL:"Local guard changed";
}
/* Keep the inherited RX events until the peer has freshly opened.
 * Never clear peer modem bits or reset peer-owned cursor fields. */
static const char *run35(struct trace35 *t)
{
    const char *err=guard35(t);
    if (err) return err;
    put35(80,0); /* RX tail */
    put35(40,0); /* TX head */
    put35(32,0); /* local interrupt suppression */
    state35(1);
    t->signals++;
    for (unsigned phase=1;phase<=3;phase++) {
        unsigned local=phase==3?0:phase;
        unsigned long start=get_timer(0);
        for (;;) {
            unsigned peer=word35(44), pending=word35(28);
            t->peer=peer;
            if (peer>4 || peer==3 || pending>1) return "Unexpected peer response";
            t->seen|=1u<<peer;
            if (word35(0)!=local || word35(40) || word35(80))
                return "Local fields changed";
            if (phase==1 && peer==2 && !pending) {
                if (word35(36) || word35(84)) return "Peer cursors not reset";
                state35(2);
                t->signals++;
                break;
            }
            if (phase==2) {
                if (peer!=2 || word35(36) || word35(84) || word35(64))
                    return "Peer closed or data pending";
                /* Downstream handle_smd_irq clears these only when open. */
                if (word35(68)) put35(68,0);
                if (word35(72)) put35(72,0);
                mb();
                if (!pending) {
                    if (word35(44)!=2 || word35(84) || word35(36) || word35(64))
                        return "Activity before close";
                    state35(0);
                    t->signals++;
                    break;
                }
            }
            if (phase==3 && (peer==4 || peer==0) && !pending) {
                if (word35(36) || word35(84)) return "Unexpected final cursors";
                put35(32,1);
                mb();
                return NULL;
            }
            if (get_timer(start)>=1000)
                return phase==1?"Opening timed out":phase==2?"Open ACK timed out":"Close timed out";
            mdelay(1);
            t->elapsed++;
        }
    }
    return "Incomplete";
}
#define SHOW35(row,...) do { snprintf(line,sizeof(line),__VA_ARGS__); v34_line(row,line); } while (0)
static void gpu35_snapshot(void)
{
    static unsigned attempted;
    struct trace35 t={0};
    char line[63];
    SHOW35(0,"GPU35 | RPM channel | No payloads");
    for (unsigned i=1;i<12;i++) SHOW35(i,"%s","");
    SHOW35(1,"Checking AP cores and GPU34 handoff");
    const char *err=attempted?"Already attempted":run35(&t);
    attempted=1;
    SHOW35(1,"Result: %s",err?err:"Open and close acknowledged");
    SHOW35(2,"Checks %u/5   CPU mismatch mask %02x",t.checks,t.cpus);
    SHOW35(3,"Initial flags TX %02x RX %02x",t.txflags,t.rxflags);
    SHOW35(4,"Signals %u   poll delay %u ms",t.signals,t.elapsed);
    SHOW35(5,"Peer state mask %02x   last %u",t.seen,t.peer);
    if (t.signals) {
        SHOW35(6,"TX state %u pending %u head/tail %u/%u",word35(0),word35(28),word35(40),word35(36));
        SHOW35(7,"RX state %u pending %u head/tail %u/%u",word35(44),word35(72),word35(84),word35(80));
    }
    SHOW35(8,"No GPU power requests sent");
    SHOW35(9,"%s",!t.signals?"Skipped | No channel writes":err?"Uncertain | Hold Power to restart":"Closed | GPU29 WinPE in 45 seconds");
    SHOW35(10,"Photo now");
    if (t.signals && err) {
#ifndef GPU35_TEST
        for (;;) mdelay(1000);
#endif
    } else mdelay(45000);
}
#undef SHOW35
