// SPDX-License-Identifier: MIT
/* Offline AP vote reconciliation. No transport or hardware access. */
#ifndef VINCE_CX38_H
#define VINCE_CX38_H
#include <stdint.h>
#include <stdbool.h>
#include "../gpu32/votes/votes.h"

enum key38 { LEVEL38, FLOOR38, ENABLE38, KEYS38 };
enum set38 { ACTIVE38, SLEEP38, SETS38 };
struct cx38 {
    uint32_t epoch;
    bool exclusive, synchronized, complete;
    unsigned known[SETS38];
    uint32_t value[SETS38][KEYS38];
};

static inline bool level38(uint32_t n)
{
    switch (n) {
    case 0: case 16: case 32: case 48: case 64: case 128:
    case 192: case 256: case 320: case 384: return true;
    default: return false;
    }
}

/* Consume decoded, acknowledged AP entries in a single owner epoch.
 * A partial update cannot establish a value for another key or set.
 * Unknown keys, malformed records and ambiguous ACKs invalidate the model. */
static inline bool observe38(struct cx38 *c, uint32_t epoch, bool ack,
                             unsigned set, uint32_t type, uint32_t id,
                             uint32_t key, uint32_t value)
{
    if (!c) return false;
    if (!epoch || c->epoch!=epoch || !ack || set>=SETS38) goto lost;
    if (type!=0x61706d73 || id!=2) return true;
    unsigned k;
    switch (key) {
    case 0x6c766c76: k=LEVEL38; break;
    case 0x6c6676: k=FLOOR38; break;
    case 0x6e657773: k=ENABLE38; break;
    default: goto lost;
    }
    if (k==ENABLE38 ? value>1 : !level38(value)) goto lost;
    c->known[set]|=1u<<k;
    c->value[set][k]=value;
    return true;
lost:
    *c=(struct cx38){0};
    return false;
}

/* Only project vlvl, preserving independent vfl and swen fields.
 * This conservative model requires explicit evidence for every field.
 * A new policy must specify whether the GPU client is active-only. */
static inline bool project38(const struct cx38 *c, uint32_t epoch, unsigned opp,
                             bool active_only, struct cx38 *out)
{
    if (!out || out==c) return false;
    *out=(struct cx38){0};
    if (!c || !epoch || epoch!=c->epoch || !c->exclusive || !c->synchronized ||
        !c->complete || opp>=sizeof(vince_policy)/sizeof(vince_policy[0]) ||
        !vince_policy[opp].peak_kbps) return false;
    for (unsigned s=0;s<SETS38;s++) {
        if (c->known[s]!=(1u<<KEYS38)-1 || !level38(c->value[s][LEVEL38]) ||
            !level38(c->value[s][FLOOR38]) || c->value[s][ENABLE38]>1 ||
            ((!s || !active_only) && !c->value[s][ENABLE38])) return false;
    }
    *out=*c;
    for (unsigned s=0;s<(active_only?1u:2u);s++) {
        uint32_t level=vince_policy[opp].cx_level;
        if (out->value[s][LEVEL38]<level) out->value[s][LEVEL38]=level;
    }
    return true;
}
#endif
