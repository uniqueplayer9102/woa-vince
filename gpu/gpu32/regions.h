// SPDX-License-Identifier: GPL-2.0+
/* Included inside regions[]. Use exact page spans with no writable alias. */
#define V32_RO (PTE_BLOCK_MEMTYPE(MT_DEVICE_NGNRNE) | PTE_BLOCK_RO | PTE_BLOCK_PXN | PTE_BLOCK_UXN)
 { .virt=0x86300000, .phys=0x86300000, .size=0x100000, .attrs=V32_RO },
 { .virt=0x00060000, .phys=0x00060000, .size=0x008000, .attrs=V32_RO },
#undef V32_RO
