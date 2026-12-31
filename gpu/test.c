// SPDX-License-Identifier: MIT
#include <assert.h>
#include <string.h>
#define MOCK
#include "probe.c"

static U mode, closed;
int D3DKMTEnumAdapters2(Enumeration *e)
{
    assert(e->count >= 2);
    if(mode==1) return -1;
    e->count=mode==2 ? 0 : 2;
    e->items[0].handle=1;
    e->items[1].handle=2;
    return 0;
}
int D3DKMTCloseAdapter(const U *h)
{
    assert(*h==++closed);
    return mode==4 ? -2 : 0;
}
int D3DKMTQueryAdapterInfo(const Query *q)
{
    if(mode==3) return -3;
    if(q->type==ADAPTERTYPE) {
        assert(q->bytes==4);
        *(U *)q->data=q->handle==1 ? 2 : 5;
    } else if(q->type==DEVICE_IDS) {
        DeviceIds *ids=q->data;
        assert(!ids->index && q->bytes==28);
        ids->vendor=0x1414;
        ids->device=0x8c;
    } else if(q->type==REGISTRY || q->type==REGISTRY_RENDER) {
        assert(q->bytes==2080 && mode==5);
        if(q->type==REGISTRY && q->handle==2) return -1;
        memcpy(q->data,q->handle==1 ? u"RegOne" : u"RegTwo",14);
    } else {
        assert(q->type==DESCRIPTION || q->type==DESCRIPTION_RENDER);
        assert(q->bytes==8192);
        if(mode==5) return 0; // Empty description on success
        if(mode==6) {
            W *name=q->data;
            for(U i=0;i<4096;i++) name[i]='A';
            name[DESC_MAX-1]=0xd800;
            return 0;
        }
        if(q->handle==2 && q->type==DESCRIPTION) return -1;
        memcpy(q->data,q->handle==1 ? u"Display" : u"SoftGPU",16);
    }
    return 0;
}
static int contains(const W *s)
{
    for(U i=0;i<used;i++) {
        U j=0;
        while(i+j<used && s[j] && report[i+j]==s[j]) ++j;
        if(!s[j]) return 1;
    }
    return 0;
}
int main(void)
{
    assert(!inventory() && closed==2);
    assert(contains(u"Display\nRender no  |  Display yes  |  Software no"));
    assert(contains(u"SoftGPU\nRender yes  |  Display no  |  Software yes"));
    assert(contains(u"Vendor 0x00001414  Device 0x0000008C"));
    mode=1; closed=0;
    assert(inventory()==1 && contains(u"0xFFFFFFFF") && !closed);
    mode=2;
    assert(!inventory() && contains(u"no adapters") && !closed);
    mode=3;
    assert(!inventory() && contains(u"unavailable: 0xFFFFFFFD") && closed==2);
    assert(contains(u"Device IDs unavailable: 0xFFFFFFFD"));
    mode=4; closed=0;
    assert(inventory()==2 && contains(u"Close failed") && closed==2);
    mode=5; closed=0;
    assert(!inventory() && closed==2 && contains(u"RegOne") && contains(u"RegTwo"));
    mode=6; closed=0;
    used=0; describe(1);
    assert(report[DESC_MAX-2]=='A' && report[DESC_MAX-1]=='\n');
    return 0;
}
