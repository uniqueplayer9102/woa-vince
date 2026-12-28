#include <stdint.h>
#include <stdio.h>
#include <errno.h>
#include <assert.h>
typedef uint32_t u32;
typedef uint16_t u16;
typedef uint8_t u8;
#define BIT(n) (1U<<(n))
#define HC ((u8 *)0x07824900UL)
#define SDHCI_POWER_CONTROL 0x29
#define SDHCI_CLOCK_CONTROL 0x2c
#define SDHCI_POWER_ON 1
#define SDHCI_POWER_180 10
#define SDHCI_CLOCK_CARD_EN 4
static u32 r[4096], stuck;
#define R(a) r[(uintptr_t)(a)&4095]
#define readl(a) R(a)
#define readw(a) R(a)
#define readb(a) R(a)
#define udelay(n) ((void)0)
static void writel(u32 v,void *a) {
 unsigned off=(uintptr_t)a&4095;
 if(off==0x78 && v==1){r[0x929]=0;r[0x92c]=3;r[0xdc]=1;}
 if(off==0xe4 && !stuck) r[0xdc]&=~v;
 if(off==0x929)r[0xdc]=2;
 R(a)=v;
}
#define writew writel
#define writeb writel
#define MCI_HC_MODE ((void *)0x07824078UL)
static int restore_host_mode(void)
{
    u32 before = readl(MCI_HC_MODE);
    u32 after;

    if (before == ~0U)
        return -EIO;
    if (!(before & BIT(0))) {
        writel(before | BIT(0), MCI_HC_MODE);
        readl(MCI_HC_MODE);
        udelay(1000);
    }
    after = readl(MCI_HC_MODE);
    if (!(after & BIT(0)) || after == ~0U)
        return -EIO;
    if (!(after & BIT(13))) {
        writel(after | BIT(13), MCI_HC_MODE);
        after = readl(MCI_HC_MODE);
    }
    printf("MCI HC_MODE %08x -> %08x\n", before, after);
    return after == (before | BIT(0) | BIT(13)) ? 0 : -EIO;
}

/* LK hands off a configured SDCC1. Enabling HC mode may clear bus
 * power and card clock. Only replay the known 1.8 V Vince handoff. */
#define PWR_BASE ((u8 *)0x07824000UL)
static int service_power(void)
{
    u32 pending = readl(PWR_BASE + 0xdc) & 15;
    u32 ack = 0;
    if (!pending)
        return 0;
    if ((pending & 3) == 3 || (pending & 12) == 12)
        return -EIO;
    if (pending & 3)
        ack |= BIT(0);
    if (pending & 12)
        ack |= BIT(2);
    for (int i=0; i<10; i++) {
        writel(pending, PWR_BASE + 0xe4);
        udelay(10);
        if (!(readl(PWR_BASE + 0xdc) & pending)) {
            writel(ack, PWR_BASE + 0xe8);
            printf("PWR event %x ack %x\n", pending, ack);
            return 0;
        }
    }
    return -EIO;
}

static int restore_bus(void)
{
    u8 power = readb(HC + SDHCI_POWER_CONTROL);
    u16 clock = readw(HC + SDHCI_CLOCK_CONTROL);
    u8 target = SDHCI_POWER_180 | SDHCI_POWER_ON;
    printf("LK power %02x clock %04x\n", power, clock);
    if (power != target || (clock & 7) != 7)
        return -EIO;
    if (restore_host_mode())
        return -EIO;
    printf("After mux HC %08x CLK %08x PWR %08x\n",
           readl(HC+0x28), readl(HC+0x2c), readl(PWR_BASE+0xdc));
    if (service_power())
        return -EIO;
    writel(15, PWR_BASE + 0xe0); /* poll power events with CPU IRQs masked */
    u8 now = readb(HC + SDHCI_POWER_CONTROL);
    if (now != target) {
        if (now && now != SDHCI_POWER_180)
            return -EIO;
        writeb(target, HC + SDHCI_POWER_CONTROL);
        for (int i=0; i<100; ++i) {
            udelay(100);
            if (service_power())
                return -EIO;
        }
    }
    if (readb(HC + SDHCI_POWER_CONTROL) != target ||
        (readw(HC + SDHCI_CLOCK_CONTROL) & ~4U) != (clock & ~4U))
        return -EIO;
    if (!(readw(HC + SDHCI_CLOCK_CONTROL) & SDHCI_CLOCK_CARD_EN))
        writew(clock, HC + SDHCI_CLOCK_CONTROL);
    udelay(2000);
    return readw(HC + SDHCI_CLOCK_CONTROL) == clock ? 0 : -EIO;
}

int main(void){
 r[0x929]=11;r[0x92c]=7;
 assert(!restore_bus() && r[0x78]==0x2001 && r[0x929]==11 && r[0x92c]==7 && !r[0xdc]);
 assert(!restore_bus());
 r[0x929]=15; assert(restore_bus() && r[0x929]==15);
 r[0x929]=11;r[0x78]=0;stuck=1;assert(restore_bus());
 puts("4 bus tests passed");
}
