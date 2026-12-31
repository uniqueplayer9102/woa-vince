// SPDX-License-Identifier: MIT
#pragma once

// Match GPU29's two descriptors in either order. Translated interrupt
// vectors belong to the HAL and need not equal the raw ACPI GSI.
static int VinceMatches(WDFCMRESLIST raw, WDFCMRESLIST translated)
{
    ULONG i;
    int memory = 0, irq = 0;
    if (!raw || !translated || WdfCmResourceListGetCount(raw) != 2 ||
        WdfCmResourceListGetCount(translated) != 2)
        return 0;
    for (i = 0; i < 2; i++) {
        PCM_PARTIAL_RESOURCE_DESCRIPTOR r = WdfCmResourceListGetDescriptor(raw, i);
        PCM_PARTIAL_RESOURCE_DESCRIPTOR t = WdfCmResourceListGetDescriptor(translated, i);
        if (!r || !t || r->Type != t->Type)
            return 0;
        switch (r->Type) {
        case CmResourceTypeMemory:
            if (r->u.Memory.Start.QuadPart != 0x01C00000 ||
                t->u.Memory.Start.QuadPart != 0x01C00000 ||
                r->u.Memory.Length != 0x40000 || t->u.Memory.Length != 0x40000)
                return 0;
            memory++;
            break;
        case CmResourceTypeInterrupt:
            if (r->u.Interrupt.Vector != 65 ||
                ((r->Flags | t->Flags) &
                 (CM_RESOURCE_INTERRUPT_MESSAGE | CM_RESOURCE_INTERRUPT_LATCHED)) ||
                r->ShareDisposition != CmResourceShareDeviceExclusive ||
                t->ShareDisposition != CmResourceShareDeviceExclusive)
                return 0;
            irq++;
            break;
        default:
            return 0;
        }
    }
    return memory == 1 && irq == 1;
}
