// SPDX-License-Identifier: MIT
// Structural mocks for policy tests only. No Windows ABI assumptions.
#include <assert.h>
#include <stddef.h>
typedef unsigned int ULONG;
enum { CmResourceTypeInterrupt = 2, CmResourceTypeMemory = 3,
       CM_RESOURCE_INTERRUPT_LATCHED = 1, CM_RESOURCE_INTERRUPT_MESSAGE = 2,
       CmResourceShareDeviceExclusive = 1 };
typedef struct {
    int Type, Flags, ShareDisposition;
    union {
        struct { struct { long long QuadPart; } Start; ULONG Length; } Memory;
        struct { ULONG Vector; } Interrupt;
    } u;
} Desc, *PCM_PARTIAL_RESOURCE_DESCRIPTOR;
typedef struct {
    ULONG count;
    Desc *d[2];
} List, *WDFCMRESLIST;
static ULONG WdfCmResourceListGetCount(List *l) { return l->count; }
static Desc *WdfCmResourceListGetDescriptor(List *l, ULONG i)
{
    assert(i < l->count && i < 2);
    return l->d[i];
}
#include "resources.h"

int main(void)
{
    Desc mem = {.Type = CmResourceTypeMemory, .u.Memory = {{0x1C00000}, 0x40000}};
    Desc irq = {.Type = CmResourceTypeInterrupt, .ShareDisposition = 1,
                .u.Interrupt = {65}};
    Desc tm = mem, ti = irq;
    List r = {2, {&mem, &irq}}, t = {2, {&tm, &ti}};
    ti.u.Interrupt.Vector = 217;
    assert(VinceMatches(&r, &t));
    assert(!VinceMatches(NULL, &t) && !VinceMatches(&r, NULL));
    t.count = 1;
    assert(!VinceMatches(&r, &t));
    t.count = 2;
    r.count = 3;
    assert(!VinceMatches(&r, &t));
    r.count = 2;
    tm.u.Memory.Start.QuadPart += 1LL << 32;
    assert(!VinceMatches(&r, &t));
    tm = mem;
    mem.u.Memory.Length--;
    assert(!VinceMatches(&r, &t));
    mem = tm;
    irq.u.Interrupt.Vector = 200;
    assert(!VinceMatches(&r, &t));
    irq.u.Interrupt.Vector = 65;
    ti.Flags = CM_RESOURCE_INTERRUPT_MESSAGE;
    assert(!VinceMatches(&r, &t));
    ti.Flags = 0;
    irq.Flags = CM_RESOURCE_INTERRUPT_LATCHED;
    assert(!VinceMatches(&r, &t));
    irq.Flags = 0;
    ti.ShareDisposition = 3;
    assert(!VinceMatches(&r, &t));
    ti.ShareDisposition = 1;
    t.d[0] = NULL;
    assert(!VinceMatches(&r, &t));
    t.d[0] = &ti;
    assert(!VinceMatches(&r, &t));
    r.d[0] = &irq;
    assert(!VinceMatches(&r, &t));
    r.d[1] = &mem;
    t.d[1] = &tm;
    assert(VinceMatches(&r, &t));
    return 0;
}
