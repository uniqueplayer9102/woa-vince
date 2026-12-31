// SPDX-License-Identifier: MIT
#define GPU29
#define main test_wddm
#include "../test.c"
#undef main
static int present, boot, freed, confClosed;
U CM_Get_Device_ID_ListW(const W *filter,W *list,U count,U flags)
{
    static const W id[]=u"ACPI\\OTHER\\0\0ACPI\\VNC0506\\0\0";
    assert(filter[0]=='A' && count>sizeof id && flags==0x101);
    if(!present) list[0]=0;
    else memcpy(list,id,sizeof id);
    return 0;
}
U CM_Locate_DevNodeW(U *dev,W *id,U flags)
{
    assert(is_gpu(id) && !flags);
    *dev=1;
    return 0;
}
U CM_Get_DevNode_Status(U *flags,U *problem,U dev,U f)
{
    assert(dev==1 && !f);
    *flags=0; *problem=28;
    return 0;
}
U CM_Get_First_Log_Conf(Handle *conf,U dev,U type)
{
    assert(dev==1 && (type==2 || type==3));
    if(boot && type==2) return 14;
    *conf=10;
    return 0;
}
U CM_Get_Next_Res_Des(Handle *next,Handle old,U type,U *kind,U flags)
{
    assert(!flags && !type);
    if(old==12) return 15;
    *kind=old==10 ? 1 : 4;
    *next=old+1;
    return 0;
}
U CM_Get_Res_Des_Data(Handle h,void *data,U bytes,U f)
{
    U *d=data;
    assert(bytes>=32 && !f);
    if(h==11) { d[2]=0x1c00000; d[3]=0; d[4]=0x1c3ffff; d[5]=0; }
    else d[3]=65;
    return 0;
}
U CM_Free_Res_Des_Handle(Handle h) { assert(h==11 || h==12); freed++; return 0; }
U CM_Free_Log_Conf_Handle(Handle h) { assert(h==10); confClosed++; return 0; }
int main(void)
{
    assert(!test_wddm());
    used=0; pnp();
    assert(contains(u"VNC0506 absent"));
    assert(is_gpu(u"acpi\\vnc0506\\0") && !is_gpu(u"ACPI\\VNC05060\\0"));
    present=1;
    for(boot=0;boot<2;boot++) {
        used=0;
        pnp();
        assert(contains(u"0x0000001C (no driver)"));
        assert(contains(boot ? u"Boot resources" : u"Allocated resources"));
        assert(contains(u"MMIO 0x01C00000 - 0x01C3FFFF"));
        assert(contains(u"IRQ 0x00000041"));
    }
    assert(freed==4 && confClosed==2);
    return 0;
}
