/* SPDX-License-Identifier: GPL-2.0+ */
/* QUP v2 FIFO only. Linux drivers/i2c/busses/i2c-qup.c register layout. */
#ifndef VINCE_QUP_H
#define VINCE_QUP_H
static inline int qup_wait(void *q, unsigned int off, u32 mask, u32 expected)
{
	for (unsigned int i = 0; i < 50000; ++i)
		if ((readl(q + off) & mask) == expected)
			return 0;
	return -1;
}

static inline int vince_qup_read(unsigned long base, unsigned int addr,
				 unsigned int reg, u8 *dst, unsigned int len)
{
	void *q = (void *)base;
	u32 word = 0;
	if (addr != 0x20 || reg > 255 || len > 6 || !len || !dst)
		return -1;
	writel(1, q + 0xc);
	if (qup_wait(q, 4, 7, 4))
		return -2;
	writel(0x207, q);
	writel(1, q + 0x408);
	if (qup_wait(q, 4, 0x14, 0x14))
		return -3;
	writel(0, q + 0x100);
	writel(0, q + 0x200);
	writel(0xc000, q + 8);
	writel(9, q + 0x150);
	writel(len + 2, q + 0x208);
	writel(1, q + 4);
	if (qup_wait(q, 4, 7, 5))
		return -4;
	writel(0x35d, q + 0x400); /* 100 kHz from 19.2 MHz */
	writel(3, q + 4);
	if (qup_wait(q, 4, 7, 7))
		return -5;
	/* START W, DATAWR(1), index, repeated START R, DATARD_STOP(len) */
	writel(0x01824081, q + 0x110);
	writel(0x87418100 | reg, q + 0x110);
	writel(len, q + 0x110);
	writel(1, q + 4);
	if (qup_wait(q, 4, 7, 5))
		return -6;
	for (unsigned int i = 0; ; i++) {
		u32 op = readl(q + 0x18);
		if ((readl(q + 0x404) & 0x38000fc) || (readl(q + 0x1c) & 0x7c))
			return -7;
		if (op & 0x300)
			writel(op & 0x300, q + 0x18);
		if (op & 0x800)
			break;
		if (i == 50000)
			return -8;
	}
	for (unsigned int i = 0; i < len + 2; ++i) {
		if (!(i & 3)) {
			if (qup_wait(q, 0x18, 32, 32))
				return -9;
			word = readl(q + 0x218);
		}
		if (i >= 2)
			dst[i - 2] = word;
		word >>= 8;
	}
	if (qup_wait(q, 0x404, 0x100, 0))
		return -10;
	writel(0, q + 4);
	return qup_wait(q, 4, 7, 4) ? -11 : 0;
}
#endif
