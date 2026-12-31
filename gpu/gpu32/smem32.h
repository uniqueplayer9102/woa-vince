// SPDX-License-Identifier: GPL-2.0+
/* Vince SMEM v11, Linux smem.c and qcom_smd.c. Reader has no write hook. */
#ifndef VINCE_SMEM32_H
#define VINCE_SMEM32_H
#define V32_MAIN 0x86300000u
#define V32_AUX  0x00060000u
typedef unsigned int v32u;
typedef v32u (*v32_read)(v32u address);
struct v32_item { v32u addr, size; };
struct v32_half { v32u state, tail, head; };
struct v32_report {
    v32u version, initialized, table, cid, flags, refs;
    struct v32_item info, fifo;
    struct v32_half tx, rx;
};

static int v32_get(v32_read rd, v32u id, struct v32_item *item)
{
    v32u entry, raw, off, size, base, limit;
    if (id >= 512) return -1;
    entry = V32_MAIN + 208 + 16*id;
    raw = rd(entry);
    if (!raw) return 0;
    if (raw != 1) return -1;
    off = rd(entry+4);
    size = rd(entry+8);
    base = rd(entry+12) & ~3u;
    if (!base) base = V32_MAIN;
    if (base != V32_MAIN && base != V32_AUX) return -1;
    limit = base == V32_MAIN ? 0x100000 : 0x8000;
    if ((off|size)&3 || !size || off > limit || size > limit-off ||
        (base == V32_MAIN && off < 208 + 512*16)) return -1;
    item->addr = base+off;
    item->size = size;
    return 1;
}

static int v32_overlap(struct v32_item a, struct v32_item b)
{
    return a.addr < b.addr+b.size && b.addr < a.addr+a.size;
}

static struct v32_half v32_side(v32_read rd, v32u p, v32u stride)
{
    struct v32_half side;
    side.state = rd(p);
    side.tail = rd(p+stride-8);
    side.head = rd(p+stride-4);
    return side;
}

static const char *v32_scan(v32_read rd, struct v32_report *r)
{
    static const v32u ids[][3] = {{13,14,338},{266,138,202}};
    struct v32_item tabs[2] = {{0}};
    v32u t, i, found = 2, stride, capacity;
    *r = (struct v32_report){0};
    r->initialized = rd(V32_MAIN+192);
    if (r->initialized != 1 || rd(V32_MAIN+204)) return "SMEM header";
    r->version = rd(V32_MAIN+92);
    if (r->version >> 16 != 11) return "Unsupported heap";
    for (t=0; t<2; t++) {
        int ok = v32_get(rd,ids[t][0],&tabs[t]);
        if (!ok) continue;
        if (ok<0 || tabs[t].size != 64*32 || tabs[t].addr < V32_MAIN)
            return "Bad allocation table";
        for (i=0; i<64; i++) {
            v32u p = tabs[t].addr+32*i;
            v32u refs = rd(p+28), flags;
            if (!refs) continue;
            flags = rd(p+24);
            if ((flags & 0x3ff) != 0x20f) continue;
            /* Little endian "rpm_requests" followed by NUL. */
            if (rd(p)!=0x5f6d7072 || rd(p+4)!=0x75716572 ||
                rd(p+8)!=0x73747365 || (rd(p+12)&255)) continue;
            if (found != 2) return "Duplicate channel";
            found = t;
            r->table = ids[t][0];
            r->cid = rd(p+20);
            r->flags = flags;
            r->refs = refs;
        }
    }
    if (found == 2) return "No packet channel";
    if (r->cid >= 64) return "Unexpected CID";
    if (v32_get(rd,ids[found][1]+r->cid,&r->info)!=1 ||
        (r->info.size!=40 && r->info.size!=88)) return "Bad info item";
    if (v32_get(rd,ids[found][2]+r->cid,&r->fifo)!=1 ||
        r->fifo.size<64 || (r->fifo.size & (r->fifo.size-1))) return "Bad FIFO item";
    if (v32_overlap(r->info,r->fifo)) return "Item overlap";
    for (t=0; t<2; t++)
        if (tabs[t].size && (v32_overlap(tabs[t],r->info) ||
                             v32_overlap(tabs[t],r->fifo))) return "Table overlap";
    stride = r->info.size/2;
    capacity = r->fifo.size/2;
    r->tx = v32_side(rd,r->info.addr,stride);
    r->rx = v32_side(rd,r->info.addr+stride,stride);
    if (r->tx.state>6 || r->rx.state>6) return "Unknown state";
    if (r->tx.tail>=capacity || r->tx.head>=capacity ||
        r->rx.tail>=capacity || r->rx.head>=capacity) return "Invalid cursor";
    if (stride==44 && ((r->tx.tail|r->tx.head|r->rx.tail|r->rx.head)&3))
        return "Unaligned cursor";
    return 0;
}
#endif
