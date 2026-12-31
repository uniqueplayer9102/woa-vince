// SPDX-License-Identifier: GPL-2.0+
/* Only the first RPM page and DT-selected APCS mailbox page need writes.
 * The FIFO shares the first page. The test never accesses FIFO bytes. */
#define V35_DEV (PTE_BLOCK_MEMTYPE(MT_DEVICE_NGNRNE) | PTE_BLOCK_PXN | PTE_BLOCK_UXN)
 { .virt=0x86300000, .phys=0x86300000, .size=0x100000, .attrs=V35_DEV | PTE_BLOCK_RO },
 { .virt=0x00060000, .phys=0x00060000, .size=0x1000, .attrs=V35_DEV },
 { .virt=0x00061000, .phys=0x00061000, .size=0x7000, .attrs=V35_DEV | PTE_BLOCK_RO },
 { .virt=0x0b011000, .phys=0x0b011000, .size=0x1000, .attrs=V35_DEV },
#undef V35_DEV
