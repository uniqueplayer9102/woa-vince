// SPDX-License-Identifier: GPL-2.0+
// Emulator only. Copy QEMU's RSDP and XSDT before appending the mock SSDT.
#include "mock.h"
static void checksum_table(u8 *p, unsigned int n, unsigned int at)
{
    u8 sum = 0;
    p[at] = 0;
    while (n) sum += p[--n];
    p[at] = -sum;
}
static ulong with_mock(ulong addr)
{
    u8 *root = (u8 *)addr, *old, *p, *x;
    u64 dst = 0, ref;
    u32 size;
    if (root[15] < 2 || memcmp(root, "RSD PTR ", 8)) return addr;
    memcpy(&ref, root + 24, 8);
    old = (u8 *)ref;
    if (!old || memcmp(old, "XSDT", 4)) return addr;
    memcpy(&size, old + 4, 4);
    if (size < 36 || size > 1960 || (size-36)%8 || sizeof(mock_ssdt)>2048) return addr;
    if (efi_allocate_pages(EFI_ALLOCATE_ANY_PAGES, EFI_ACPI_RECLAIM_MEMORY, 1, &dst))
        return addr;
    p = (u8 *)dst;
    x = p + 64;
    memcpy(p, root, 36);
    memcpy(x, old, size);
    memcpy(p+2048, mock_ssdt, sizeof(mock_ssdt));
    ref = dst + 2048;
    memcpy(x+size, &ref, 8);
    size += 8;
    memcpy(x+4, &size, 4);
    checksum_table(x,size,9);
    ref = dst+64;
    memcpy(p+24,&ref,8);
    checksum_table(p,36,32);
    printf("GPU29 synthetic SSDT appended to XSDT\\n");
    return dst;
}
