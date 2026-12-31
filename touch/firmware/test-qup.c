/* SPDX-License-Identifier: GPL-2.0+ */
/* Host test for vince_qup.h validation paths using a tiny MMIO mock.
 * Only the argument-validation branch (-1) and the first wait path are
 * exercised; real I2C/FIFO behaviour needs the handset. */
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

typedef uint8_t u8;
typedef uint32_t u32;

/* Backing store for the mocked QUP v2 register block (span 0x600). */
static uint8_t regs[0x600];
static bool seen_reset;

static u32 readl(void *reg)
{
	return __atomic_load_n((u32 *)reg, __ATOMIC_RELAXED);
}

static void writel(u32 value, void *reg)
{
	__atomic_store_n((u32 *)reg, value, __ATOMIC_RELAXED);
	if (reg == (void *)regs + 0xc)
		seen_reset = true;
}

#include "vince_qup.h"

int main(void)
{
	unsigned long base = (unsigned long)(uintptr_t)regs;
	u8 dst[8];

	memset(dst, 0xa5, sizeof(dst));

	/* Validation runs before any bus touch: -1 with no register writes. */
	memset(regs, 0, sizeof(regs));
	seen_reset = false;
	assert(vince_qup_read(base, 0x20, 0x06, dst, 0) == -1);
	assert(vince_qup_read(base, 0x21, 0x06, dst, 6) == -1);
	assert(vince_qup_read(base, 0x20, 0x100, dst, 6) == -1);
	assert(vince_qup_read(base, 0x20, 256, dst, 6) == -1);
	assert(vince_qup_read(base, 0x20, 6, dst, 7) == -1);
	assert(vince_qup_read(base, 0x20, 6, NULL, 6) == -1);
	assert(seen_reset == false);
	assert(memcmp(dst, "\xa5\xa5\xa5\xa5\xa5\xa5\xa5\xa5", 8) == 0);

	/* reg == 255 is inside the 8-bit RMI register space: accepted,
	 * reaches the controller and blocks on the first SW reset wait
	 * because the mock never clears the reset bit. */
	memset(regs, 0, sizeof(regs));
	seen_reset = false;
	assert(vince_qup_read(base, 0x20, 255, dst, 6) == -2);
	assert(seen_reset == true);

	/* len 1..6 are all accepted by validation (they fail the same
	 * mocked reset wait, which proves the bounds check passed). */
	for (unsigned int len = 1; len <= 6; len++) {
		memset(regs, 0, sizeof(regs));
		assert(vince_qup_read(base, 0x20, 6, dst, len) == -2);
	}
	assert(vince_qup_read(base, 0x20, 6, dst, 6) != 0);
	return 0;
}
