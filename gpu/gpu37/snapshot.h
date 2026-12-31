// SPDX-License-Identifier: GPL-2.0+
#define VINCE_HISTORY_ONLY
#ifdef VINCE37_TEST
#include "../gpu36/snapshot.h"
#else
#include "history36.h"
#endif
#undef VINCE_HISTORY_ONLY

/* Only interpret the nine scalar entries in the GPU36 handset layout.
 * Never treat the three trailing words of each frame as an extra key. */
struct entry37 { unsigned key, value; };
static const char *decode37(const struct history36 *h, struct entry37 entries[9])
{
    struct result36 r={0};
    const char *err=frames36(h->tx,72,0,&r);
    if (!err) err=frames36(h->rx,30,1,&r);
    if (err) return err;
    if (r.count!=3 || r.matched!=3 || r.extra!=3) return "GPU36 counts changed";
    for (unsigned i=0;i<3;i++) {
        const struct packet36 *p=&r.req[i];
        if (p->id!=i+1 || p->set || p->type!=(i==2?0x61706d73:0x616f646c) ||
            p->instance!=(i==1?6u:3u) || p->wire!=76 || p->declared!=64 ||
            p->keys!=3 || !p->ack) return "GPU36 request changed";
        const unsigned *kv=h->tx+24*i+12;
        for (unsigned j=0;j<3;j++,kv+=3) {
            if (kv[1]!=4) return "Non-scalar key";
            for (unsigned k=0;k<j;k++)
                if (entries[3*i+k].key==kv[0]) return "Duplicate key";
            entries[3*i+j]=(struct entry37){kv[0],kv[2]};
        }
    }
    return NULL;
}

/* Qualcomm RPM SMD regulator parameter names, little endian. */
static const char *label37(unsigned key)
{
    switch (key) {
    case 0x6e657773: return "swen enable";
    case 0x7675: return "uv voltage uV";
    case 0x616d: return "ma load mA";
    case 0x646d736c: return "lsmd LDO mode";
    case 0x646d7373: return "ssmd SMPS mode";
    case 0x6e656370: return "pcen pin mask";
    case 0x646d6370: return "pcmd pin mode";
    case 0x71657266: return "freq index";
    case 0x7268: return "hr headroom";
    case 0x6d71: return "qm quiet mode";
    case 0x6e736572: return "resn reason";
    case 0x6e726f63: return "corn corner";
    case 0x61707962: return "bypa no bypass";
    case 0x636676: return "vfc floor";
    case 0x6c766c76: return "vlvl level";
    case 0x6c6676: return "vfl floor";
    default: return "unknown";
    }
}

static void gpu37_snapshot(void)
{
    static const char *const rails[]={"LDOA3","LDOA6","SMPA3"};
    struct history36 h,again;
    struct entry37 entries[9];
    char line[63];
    SHOW36(0,"GPU37 | RPM active requests | Historical only");
    for (unsigned i=1;i<12;i++) SHOW36(i,"%s","");
    const char *err=capture36(&h);
    if (!err) {
        mdelay(100);
        err=capture36(&again);
        if (!err && memcmp(&h,&again,sizeof(h))) err="FIFO changed";
    }
    if (!err) err=decode37(&h,entries);
    if (err) {
        SHOW36(1,"Stopped | %s",err);
    } else {
        SHOW36(1,"3 ACKs | Rail   Key hex   Value decimal   Meaning");
        for (unsigned i=0;i<9;i++) {
            const struct entry37 *e=&entries[i];
            SHOW36(2+i,"ID %u     %s  %08x  %10u      %s",
                   i/3+1,rails[i/3],e->key,e->value,label37(e->key));
        }
    }
    SHOW36(11,"Read only | Photo now | WinPE in 45 seconds");
    mdelay(45000);
}
#undef SHOW36
