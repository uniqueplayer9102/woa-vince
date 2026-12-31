// SPDX-License-Identifier: MIT
// ARM64 WinPE adapter inventory. ABI subset from the Windows SDK d3dkmthk.h.
typedef unsigned int U;
typedef unsigned short W;
typedef struct { U handle, luidLow, luidHigh, sources, precise; } Adapter;
typedef struct { U count; Adapter *items; } Enumeration;
typedef struct { U handle, type; void *data; U bytes; } Query;
_Static_assert(sizeof(Adapter)==20 && sizeof(Enumeration)==16 && sizeof(Query)==24,"Win64 layout");
enum { MAX_ADAPTERS=16, ADAPTERTYPE=15, DESCRIPTION=65, DESCRIPTION_RENDER=66, REGISTRY=8, REGISTRY_RENDER=54, DEVICE_IDS=31, DESC_MAX=72 };
#ifdef MOCK
#define API
#else
#define API __declspec(dllimport)
#endif
API int D3DKMTEnumAdapters2(Enumeration *);
API int D3DKMTQueryAdapterInfo(const Query *);
API int D3DKMTCloseAdapter(const U *);

static Adapter adapters[MAX_ADAPTERS];
// Registry info consists of four MAX_PATH strings, adapter name first.
static W description[4096], report[4096];
typedef struct { U index, vendor, device, subvendor, subsystem, revision, bus; } DeviceIds;
_Static_assert(sizeof(DeviceIds)==28 && DESC_MAX<260,"D3DKMT limits");
static U used;

static void append(const W *s)
{
    while (*s && used < 4095) report[used++]=*s++;
    report[used]=0;
}

static void hex(U value)
{
    W digits[9];
    digits[8]=0;
    for(int i=7;i>=0;i--,value>>=4) digits[i]=u"0123456789ABCDEF"[value & 15];
    append(u"0x");
    append(digits);
}

#ifdef GPU29
#include "gpu29/pnp.h"
#endif
static void describe(U handle)
{
    static const U keys[]={DESCRIPTION, DESCRIPTION_RENDER, REGISTRY, REGISTRY_RENDER};
    int status=-1;
    for(U i=0;i<sizeof keys/sizeof keys[0];++i) {
        Query name={handle,keys[i],description,i<2 ? sizeof description : 4*260*sizeof(W)};
        description[0]=0;
        status=D3DKMTQueryAdapterInfo(&name);
        if(!status && description[0]) break;
    }
    description[DESC_MAX]=0;
    if(description[DESC_MAX-1]>=0xd800 && description[DESC_MAX-1]<=0xdbff)
        description[DESC_MAX-1]=0;
    append(!status && description[0] ? description : u"Unnamed adapter");
    append(u"\n");
    U flags=0;
    Query type={handle,ADAPTERTYPE,&flags,sizeof flags};
    status=D3DKMTQueryAdapterInfo(&type);
    if(status) {
        append(u"Adapter type unavailable: ");
        hex((U)status);
    } else {
        append(flags&1 ? u"Render yes" : u"Render no");
        append(flags&2 ? u"  |  Display yes" : u"  |  Display no");
        append(flags&4 ? u"  |  Software yes" : u"  |  Software no");
        append(u"\nFlags ");
        hex(flags);
    }
    DeviceIds ids={0};
    Query id={handle,DEVICE_IDS,&ids,sizeof ids};
    status=D3DKMTQueryAdapterInfo(&id);
    if(status) {
        append(u"\nDevice IDs unavailable: ");
        hex((U)status);
    } else {
        append(u"\nVendor ");
        hex(ids.vendor);
        append(u"  Device ");
        hex(ids.device);
    }
    append(u"\n");
}

static U inventory(void)
{
    used=0;
#ifdef GPU29
    pnp();
    append(u"\n\n");
#endif
    Enumeration list={MAX_ADAPTERS,adapters};
    int status=D3DKMTEnumAdapters2(&list);
    if(status) {
        append(u"Adapter enumeration failed: ");
        hex((U)status);
        return 1;
    }
    if(!list.count) append(u"Windows returned no adapters.\n");
    U result=0;
    for(U i=0;i<list.count && i<MAX_ADAPTERS;i++) {
        U handle=adapters[i].handle;
        describe(handle);
        status=D3DKMTCloseAdapter(&handle);
        if(status) {
            append(u"Close failed: ");
            hex((U)status);
            append(u"\n");
            result=2;
        }
        append(u"\n");
    }
    append(u"Windows driver capabilities only. No rendering test.");
    return result;
}

#ifndef MOCK
API int MessageBoxW(void *,const W *,const W *,U);
API void ExitProcess(U);
void start(void)
{
    U result=inventory();
    MessageBoxW(0,report,u"Vince GPU  |  WDDM adapters",0x40000);
    ExitProcess(result);
}
#endif
