// SPDX-License-Identifier: MIT
// cfgmgr32 ABI for Win64. Inspect PnP metadata only. No register access.
typedef unsigned long long Handle;
API U CM_Get_Device_ID_ListW(const W *, W *, U, U);
API U CM_Locate_DevNodeW(U *,W *,U);
API U CM_Get_DevNode_Status(U *,U *,U,U);
API U CM_Get_First_Log_Conf(Handle *,U,U);
API U CM_Get_Next_Res_Des(Handle *,Handle,U,U *,U);
API U CM_Get_Res_Des_Data(Handle,void *,U,U);
API U CM_Free_Res_Des_Handle(Handle);
API U CM_Free_Log_Conf_Handle(Handle);
static W idsBuffer[32768];
static U descriptor[256];

static int is_gpu(const W *id)
{
    const W *prefix=u"ACPI\\VNC0506\\";
    while (*prefix) {
        U c=*id++;
        if(c>='a' && c<='z') c-=32;
        if(c!=*prefix++) return 0;
    }
    return *id!=0;
}

static void resources(U dev)
{
    Handle conf=0, prev=0;
    U rc=CM_Get_First_Log_Conf(&conf,dev,2); // ALLOC_LOG_CONF
    if(rc) {
        append(u"\nAllocated config RC "); hex(rc);
        rc=CM_Get_First_Log_Conf(&conf,dev,3); // BOOT_LOG_CONF
        if(rc) { append(u"\nBoot config RC "); hex(rc); return; }
        append(u"\nBoot resources");
    } else append(u"\nAllocated resources");
    for(U i=0;i<32;i++) {
        Handle next=0;
        U kind=0;
        rc=CM_Get_Next_Res_Des(&next,prev ? prev : conf,0,&kind,0);
        if(prev) CM_Free_Res_Des_Handle(prev);
        prev=0;
        if(rc==15) break;
        if(rc) { append(u"\nResource list RC "); hex(rc); break; }
        prev=next;
        if(kind!=1 && kind!=4) continue;
        rc=CM_Get_Res_Des_Data(next,descriptor,sizeof descriptor,0);
        if(rc) { append(u"\nResource data RC "); hex(rc); continue; }
        if(kind==1) {
            // MEM_DES stores 64-bit inclusive base and end after two DWORDs.
            append(u"\nMMIO ");
            if(descriptor[3] || descriptor[5]) append(u"outside 32-bit range");
            else { hex(descriptor[2]); append(u" - "); hex(descriptor[4]); }
        } else {
            append(u"\nIRQ "); hex(descriptor[3]);
        }
    }
    if(prev) CM_Free_Res_Des_Handle(prev);
    CM_Free_Log_Conf_Handle(conf);
}

static void pnp(void)
{
    append(u"GPU29  |  ACPI device check\n");
    U rc=CM_Get_Device_ID_ListW(u"ACPI",idsBuffer,32768,0x101);
    if(rc) { append(u"ACPI list RC "); hex(rc); return; }
    idsBuffer[32767]=0;
    for(U i=0;i<32767 && idsBuffer[i];i++) {
        W *id=idsBuffer+i;
        if(is_gpu(id)) {
            U dev=0, flags=0, problem=0;
            append(id);
            rc=CM_Locate_DevNodeW(&dev,id,0);
            if(rc) { append(u"\nLocate RC "); hex(rc); return; }
            rc=CM_Get_DevNode_Status(&flags,&problem,dev,0);
            if(rc) { append(u"\nStatus RC "); hex(rc); }
            else {
                append(u"\nStatus "); hex(flags);
                append(u"  Problem "); hex(problem);
                if(problem==28) append(u" (no driver)");
            }
            resources(dev);
            return;
        }
        while(idsBuffer[i]) i++;
    }
    append(u"VNC0506 absent from present ACPI devices");
}
