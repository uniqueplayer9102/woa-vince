// SPDX-License-Identifier: MIT
// Offline model only. No packets, transport callbacks, timers or hardware.
#ifndef VINCE_MOCK_VOTES_H
#define VINCE_MOCK_VOTES_H
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

struct gpu_policy {
    uint32_t hz, corner, cx_level, mem_corner, ldo_allowed, bus_index, peak_kbps;
};
static const struct gpu_policy vince_policy[] = {
#include "profile.inc"
};

/* Logical path requirements, not RPM resource numbers or encoded requests. */
enum vote { CX_ACTIVE, CX_SLEEP, DDR_ACTIVE, DDR_SLEEP, CONFIG_ACTIVE, VOTE_COUNT };
enum phase { IDLE, ACQUIRING, HELD, RESTORING, DONE, UNCERTAIN };
enum outcome { ACCEPTED, DEFINITELY_UNAPPLIED, AMBIGUOUS };
struct lease {
    uint32_t epoch;
    unsigned owned, known;
    uint32_t base[VOTE_COUNT];
};
struct change {
    uint32_t id;
    enum vote path;
    uint32_t target;
};
struct transaction {
    enum phase phase;
    struct lease original;
    uint32_t current[VOTE_COUNT], target[VOTE_COUNT], serial;
    struct change pending;
    unsigned stack[VOTE_COUNT], depth;
};

static inline bool valid_lease(const struct lease *l)
{
    unsigned all = (1u << VOTE_COUNT) - 1;
    return l && l->epoch && l->owned == all && l->known == all;
}

/* Inputs are abstract aggregate floors. Unknown config bandwidth fails closed. */
static inline bool begin_votes(struct transaction *t, const struct lease *l,
                               unsigned level, uint32_t config_kbps)
{
    if (!t || t->phase != IDLE || !valid_lease(l) || !config_kbps ||
        level >= sizeof(vince_policy)/sizeof(vince_policy[0]))
        return false;
    const struct gpu_policy *p = &vince_policy[level];
    if (!p->peak_kbps) return false; /* idle level */
    uint32_t floors[VOTE_COUNT] = {
        p->cx_level, p->cx_level, p->peak_kbps, p->peak_kbps, config_kbps
    };
    *t = (struct transaction){ .phase = ACQUIRING, .original = *l };
    for (unsigned i=0; i<VOTE_COUNT; i++) {
        t->current[i] = l->base[i];
        t->target[i] = floors[i] > l->base[i] ? floors[i] : l->base[i];
    }
    return true;
}

static inline bool retain_lease(struct transaction *t, const struct lease *l)
{
    bool same = valid_lease(l) && t->original.epoch == l->epoch;
    for (unsigned i=0; same && i<VOTE_COUNT; i++)
        same = l->base[i] == t->original.base[i];
    if (!same) t->phase = UNCERTAIN;
    return same;
}

/* One outstanding operation. IDs are local to this simulation. */
static inline bool next_vote(struct transaction *t, const struct lease *l,
                             struct change *out)
{
    if (!t || !out || (t->phase != ACQUIRING && t->phase != RESTORING) ||
        !retain_lease(t,l) || t->pending.id) return false;
    unsigned i;
    if (t->phase == ACQUIRING) {
        for (i=0; i<VOTE_COUNT && t->current[i]==t->target[i]; i++) {}
        if (i==VOTE_COUNT) { t->phase=HELD; return false; }
    } else {
        if (!t->depth) { t->phase=DONE; return false; }
        i=t->stack[t->depth-1];
    }
    t->pending=(struct change){++t->serial, (enum vote)i,
        t->phase==RESTORING ? t->original.base[i] : t->target[i]};
    *out=t->pending;
    return true;
}

static inline bool complete_vote(struct transaction *t, const struct lease *l,
                                 uint32_t id, enum outcome status)
{
    if (!t || !id || (t->phase != ACQUIRING && t->phase != RESTORING) ||
        !retain_lease(t,l) || t->pending.id != id) return false;
    if (status==ACCEPTED) {
        unsigned i=t->pending.path;
        t->current[i]=t->pending.target;
        if (t->phase==ACQUIRING) t->stack[t->depth++]=i;
        else --t->depth;
    } else if (status==DEFINITELY_UNAPPLIED && t->phase==ACQUIRING) {
        t->phase=RESTORING;
    } else {
        t->phase=UNCERTAIN;
        return true; /* preserve pending record for reconciliation */
    }
    t->pending.id=0;
    return true;
}

static inline bool release_votes(struct transaction *t, const struct lease *l,
                                 bool consumer_quiesced)
{
    if (!t || t->phase!=HELD || !retain_lease(t,l) || !consumer_quiesced)
        return false;
    t->phase=RESTORING;
    return true;
}
#endif
