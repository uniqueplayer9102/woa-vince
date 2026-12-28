// SPDX-License-Identifier: GPL-2.0+
/* MSM8953 BLSP1 QUP3. See Linux gcc-msm8953.c and pinctrl-msm8953.c. */
#include <config.h>
#include <asm/io.h>
#include <linux/delay.h>
#include <stdio.h>
#include "vince_qup.h"

#define GCC ((void *)0x01800000UL)
#define PIN(n) ((void *)(0x01000000UL + (n) * 4096))
#define QUP3 0x078b7000UL

static int wait_clear(void *reg, u32 mask)
{
	for (int i = 0; i < 1000; i++) {
		if (!(readl(reg) & mask))
			return 0;
		udelay(1);
	}
	return -1;
}

static int touch_start(void)
{
	printf("BLSP AHB %08x I2C3 %08x CFG %08x\n",
	       readl(GCC + 0x1008), readl(GCC + 0x4020), readl(GCC + 0x4004));
	setbits_le32(GCC + 0x45004, BIT(10));
	if (wait_clear(GCC + 0x1008, BIT(31)))
		return -1;
	/* XO at 19.2 MHz, HID divider 1. */
	clrsetbits_le32(GCC + 0x4004, 0x371f, 1);
	setbits_le32(GCC + 0x4000, 1);
	if (wait_clear(GCC + 0x4000, 1))
		return -2;
	setbits_le32(GCC + 0x4020, 1);
	if (wait_clear(GCC + 0x4020, BIT(31)))
		return -3;
	printf("GPIO 10/11 %x %x reset %x:%x IRQ %x:%x\n",
	       readl(PIN(10)), readl(PIN(11)), readl(PIN(64)),
	       readl(PIN(64)+4), readl(PIN(65)), readl(PIN(65)+4));
	/* Device tree active state. No PMIC or controller firmware writes. */
	clrsetbits_le32(PIN(10), 0x3ff, 2 << 2);
	clrsetbits_le32(PIN(11), 0x3ff, 2 << 2);
	clrsetbits_le32(PIN(65), 0x3ff, (3 << 6) | 3);
	mdelay(200);
	writel(0, PIN(64)+4);
	clrsetbits_le32(PIN(64), 0x3ff, BIT(9) | (3 << 6) | 3);
	mdelay(20);
	writel(2, PIN(64)+4);
	mdelay(200);
	printf("Reset %x IRQ %x SDA %x SCL %x\n", readl(PIN(64)+4),
	       readl(PIN(65)+4), readl(PIN(10)+4), readl(PIN(11)+4));
	return 0;
}

#include "vince_rmi.h"
void vince_mark(unsigned int row, const char *s);

static int dsx_read(unsigned int reg, u8 *buf, unsigned int len)
{
	int rc = vince_qup_read(QUP3, 0x20, reg, buf, len);
	if (rc)
		printf("Read %02x rc %d STATE %x OP %x ERR %x I2C %x\n", reg, rc,
		       readl((void *)(QUP3+4)), readl((void *)(QUP3+0x18)),
		       readl((void *)(QUP3+0x1c)), readl((void *)(QUP3+0x404)));
	return rc;
}

int vince_touch_test(void);
int vince_touch_test(void)
{
	u8 b[8];
	char line[64];
	unsigned int x = 0, y = 0, count = 0, last = 3;
	int rc;

	vince_mark(0, "Vince v23 | Synaptics DSX | RAM test");
	vince_mark(1, "Starting QUP3 clocks and GPIO");
	rc = touch_start();
	if (rc) {
		printf("Touch clock error %d\n", rc);
		goto fail;
	}
	vince_mark(1, "Reading RMI page 0             ");
	if (dsx_read(0xe9, b, 6))
		goto fail;
	printf("PDT %02x %02x %02x %02x %02x %02x\n",
	       b[0], b[1], b[2], b[3], b[4], b[5]);
	if (b[5] != 0x34 || dsx_read(0xe3, b, 6))
		goto fail;
	printf("PDT %02x %02x %02x %02x %02x %02x\n",
	       b[0], b[1], b[2], b[3], b[4], b[5]);
	if (b[5] != 1 || b[3] != 4 || dsx_read(0xdd, b, 6))
		goto fail;
	printf("PDT %02x %02x %02x %02x %02x %02x\n",
	       b[0], b[1], b[2], b[3], b[4], b[5]);
	if (b[5] != 0x12 || b[3] != 6 || b[0] != 0x4c || b[2] != 0x13 ||
	    dsx_read(0x54, b, 3) || (b[1] & 3) != 2 ||
	    dsx_read(0x1f, b, 1) || (b[0] & 0x1f) != 0x1f)
		goto fail;
	vince_mark(1, "F12 found. Draw with one finger.");
	for (unsigned int i = 0; i < 15000; i++) {
		unsigned int status;
		if (dsx_read(4, b, 2) || dsx_read(6, b, 6))
			goto fail;
		status = vince_decode(b, 6, &x, &y);
		if (status == 1 && last != 1)
			count++;
		if (status != last || !(i % 5)) {
			snprintf(line, sizeof(line), "%s  X %4u  Y %4u  presses %4u  %5u",
				 status == 1 ? "DOWN" : status ? "????" : "UP  ",
				 x, y, count, i);
			vince_mark(2, line);
		}
		last = status;
		if (status == 1 && x < 1080 && y < 2160) {
			for (int dy = -6; dy <= 6; dy++)
				for (int dx = -6; dx <= 6; dx++)
					if (x+dx < 1080 && y+dy < 2160) {
						volatile u8 *p = (volatile u8 *)0x90001000UL +
							((y+dy)*1080+x+dx)*3;
						p[0] = 32; p[1] = 255; p[2] = 220;
					}
		}
		mdelay(16);
	}
	vince_mark(3, "Test finished. Hold power + volume down.");
	return 1;
fail:
	vince_mark(3, "Touch probe stopped. See log above.");
	return 1;
}
