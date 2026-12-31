// SPDX-License-Identifier: GPL-2.0+
#include "smem32.h"
extern void vince_mark(unsigned int row, const char *s);
static v32u v36_hw(v32u addr)
{
    return readl((void *)(unsigned long)addr);
}

/* The two 44-byte word halves start with state followed by eight flags.
 * Require the exact allocation observed on Vince before reading flags. */
static const char *v36_sample(struct v32_report *r, unsigned flags[2])
{
    struct v32_report after;
    const char *err=v32_scan(v36_hw,r);
    if (err) return err;
    if (r->table!=13 || r->cid!=4 || r->flags!=0x20f || r->refs!=1 ||
        r->info.addr!=V32_AUX || r->info.size!=88 ||
        r->fifo.addr!=V32_AUX+0x800 || r->fifo.size!=2048)
        return "Unexpected RPM allocation";
    for (unsigned i=0;i<2;i++) {
        flags[i]=0;
        for (unsigned j=0;j<8;j++) {
            unsigned value=v36_hw(r->info.addr+44*i+4*(j+1));
            if (value>1) return "Nonbinary flag";
            flags[i]|=value<<j;
        }
    }
    err=v32_scan(v36_hw,&after);
    if (err) return err;
    if (memcmp(r,&after,sizeof(after))) return "Changed during read";
    if (r->tx.state!=0 || r->rx.state!=4) return "State differs from GPU33";
    if (r->tx.head!=r->tx.tail || r->rx.head!=r->rx.tail)
        return "Queue not empty";
    return NULL;
}

static void v36_line(unsigned row, char *line)
{
    size_t n=strlen(line);
    memset(line+n,' ',62-n);
    line[62]=0;
    vince_mark(row,line);
}
#define SHOW36(row,...) do { snprintf(line,sizeof(line),__VA_ARGS__); v36_line(row,line); } while (0)

struct history36 { unsigned tx[72], rx[30]; };
struct packet36 {
    unsigned id, wire, declared, type, instance, set, keys, ack;
};
struct result36 {
    struct packet36 req[6];
    unsigned count, matched, extra, offset, wire, service;
    const char *side;
};

static const char *guard36(void)
{
    struct v32_report r;
    unsigned flags[2];
    const char *err=v36_sample(&r,flags);
    if (err) return err;
    if (flags[0]!=0x80 || flags[1]!=0xe7) return "Unexpected flags";
    if (r.tx.head!=288 || r.rx.head!=120) return "Unexpected cursors";
    return NULL;
}

static const char *capture36(struct history36 *h)
{
    const char *err=guard36();
    if (err) return err;
    for (unsigned i=0;i<72;i++) h->tx[i]=v36_hw(V32_AUX+0x800+4*i);
    for (unsigned i=0;i<30;i++) h->rx[i]=v36_hw(V32_AUX+0xc00+4*i);
    return guard36();
}

/* Count words locally. Check wire lengths in bytes before converting. */
static const char *frames36(const unsigned *p, unsigned words, unsigned rx,
                            struct result36 *r)
{
    r->side=rx?"RX":"TX";
    r->offset=0;
    while (words) {
        r->wire=r->service=0;
        if (words<5) return "Short SMD header";
        r->wire=p[0];
        if ((p[0]&3) || p[0]<8 || p[0]>(words-5)*4) return "SMD length";
        if (p[1]|p[2]|p[3]|p[4]) return "SMD reserved words";
        unsigned n=p[0]/4;
        const unsigned *q=p+5;
        r->service=q[0];
        if (q[0]!=0x00716572) return "Unknown RPM service";
        if (rx) {
            if (n!=5 || q[1]!=12 || q[2]!=0x2367736d || q[3]!=4)
                return "Invalid ACK or error reply";
            unsigned j=0;
            while (j<r->count && r->req[j].id!=q[4]) j++;
            if (j==r->count) return "Unmatched ACK";
            if (r->req[j].ack) return "Duplicate ACK";
            r->req[j].ack=1;
            r->matched++;
        } else {
            if (n<7 || q[1]<20 || q[1]>(n-2)*4 || q[6]!=q[1]-20 ||
                (q[6]&3)) return "RPM length";
            if (!q[2] || q[3]>1 || !q[4]) return "Request fields";
            for (unsigned j=0;j<r->count;j++)
                if (r->req[j].id==q[2]) return "Duplicate ID";
            if (r->count>=6) return "Too many requests";
            struct packet36 *a=&r->req[r->count++];
            a->wire=n*4;
            a->declared=q[1]+8;
            a->id=q[2];
            a->set=q[3];
            a->type=q[4];
            a->instance=q[5];
            if (a->wire!=a->declared) {
                if (a->wire-a->declared!=12) return "Unexpected trailing bytes";
                r->extra++;
            }
            unsigned end=a->declared/4;
            for (unsigned j=7;j<end;) {
                if (end-j<2 || !q[j] || !q[j+1] || (q[j+1]&3) ||
                    q[j+1]>(end-j-2)*4) return "Invalid KVP";
                j+=2+q[j+1]/4;
                a->keys++;
            }
            if (!a->keys) return "Empty request";
        }
        words-=5+n;
        p+=5+n;
        r->offset+=4*(5+n);
    }
    return NULL;
}

#ifndef VINCE_HISTORY_ONLY
static void gpu36_snapshot(void)
{
    struct history36 h,again;
    struct result36 r={0};
    char line[63];
    SHOW36(0,"GPU36 | Historical RPM traffic | Read only");
    for (unsigned i=1;i<12;i++) SHOW36(i,"%s","");
    const char *err=capture36(&h);
    if (!err) {
        mdelay(100);
        err=capture36(&again);
        if (!err && memcmp(&h,&again,sizeof(h))) err="FIFO changed";
    }
    if (!err) err=frames36(h.tx,72,0,&r);
    if (!err) err=frames36(h.rx,30,1,&r);
    if (!err && r.matched!=r.count) err="Missing ACK";
    SHOW36(1,"%s",err?err:r.extra?"IDs match | extra 12 bytes on some frames":"Strict v0 match");
    SHOW36(2,"TX records %u   ACK matches %u   +12 frames %u",r.count,r.matched,r.extra);
    if (err && r.side)
        SHOW36(3,"%s offset %u wire %u service %08x",r.side,r.offset,r.wire,r.service);
    else SHOW36(3,"ID       resource instance set wire/decl keys ACK");
    for (unsigned i=0;i<r.count;i++) {
        struct packet36 *a=&r.req[i];
        SHOW36(4+i,"%08x %08x %08x %u   %u/%u   %u   %u",
               a->id,a->type,a->instance,a->set,a->wire,a->declared,a->keys,a->ack);
    }
    SHOW36(10,"No channel writes or power requests");
    SHOW36(11,"Photo now | GPU29 WinPE in 45 seconds");
    mdelay(45000);
}
#undef SHOW36
#endif
