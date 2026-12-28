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
static int emulate;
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
 if(off==0x78 && emulate){v=emulate==1?1:0;r[0xdc]=2;}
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
    /* Vince reads back 1. Linux and LK request FF_CLK_SW_RST_DIS
     * without requiring readback. Still require HC_MODE_EN. */
    return after != ~0U && (after & BIT(0)) ? 0 : -EIO;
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

static int bus_error(const char *step)
{
    printf("Stopped at %s: power=%02x clock=%04x\n",step,
           readb(HC+SDHCI_POWER_CONTROL), readw(HC+SDHCI_CLOCK_CONTROL));
    printf("Mode=%08x pending=%08x mask=%08x ack=%08x\n",
           readl(MCI_HC_MODE),readl(PWR_BASE+0xdc),
           readl(PWR_BASE+0xe0),readl(PWR_BASE+0xe8));
    return -EIO;
}

static int restore_bus(void)
{
    u8 power = readb(HC + SDHCI_POWER_CONTROL);
    u16 clock = readw(HC + SDHCI_CLOCK_CONTROL);
    u8 target = SDHCI_POWER_180 | SDHCI_POWER_ON;
    printf("LK power %02x clock %04x\n", power, clock);
    if (power != target)
        return bus_error("LK power");
    if ((clock & 7) != 7)
        return bus_error("LK clock");
    if (restore_host_mode())
        return bus_error("HC mode");
    printf("After mux HC %08x CLK %08x PWR %08x\n",
           readl(HC+0x28), readl(HC+0x2c), readl(PWR_BASE+0xdc));
    if (service_power())
        return bus_error("initial event");
    writel(15, PWR_BASE + 0xe0);
    u8 now = readb(HC + SDHCI_POWER_CONTROL);
    if (now != target) {
        if (now && now != SDHCI_POWER_180)
            return bus_error("unexpected voltage");
        /* LK sdhci_set_bus_power_on selects voltage before enabling power. */
        writeb(SDHCI_POWER_180, HC + SDHCI_POWER_CONTROL);
        udelay(100);
        if (service_power())
            return bus_error("voltage event");
        writeb(target, HC + SDHCI_POWER_CONTROL);
        for (int i=0; i<100; ++i) {
            udelay(100);
            if (service_power())
                return bus_error("bus event");
        }
    }
    if (readb(HC + SDHCI_POWER_CONTROL) != target)
        return bus_error("power readback");
    if ((readw(HC + SDHCI_CLOCK_CONTROL) & ~7U) != (clock & ~7U))
        return bus_error("divider");
    if ((readw(HC + SDHCI_CLOCK_CONTROL) & 3) != 3) {
        writew((clock & ~7U) | 1, HC + SDHCI_CLOCK_CONTROL);
        for (int i=0; i<200 && !(readw(HC+SDHCI_CLOCK_CONTROL)&2); ++i)
            udelay(100);
        if ((readw(HC+SDHCI_CLOCK_CONTROL)&3) != 3)
            return bus_error("clock stable");
    }
    if (!(readw(HC + SDHCI_CLOCK_CONTROL) & SDHCI_CLOCK_CARD_EN))
        writew(clock, HC + SDHCI_CLOCK_CONTROL);
    udelay(2000);
    return readw(HC + SDHCI_CLOCK_CONTROL) == clock ? 0 : bus_error("clock readback");
}

int main(void){
 r[0x929]=11;r[0x92c]=7;
 assert(!restore_bus() && r[0x78]==0x2001 && r[0x929]==11 && r[0x92c]==7 && !r[0xdc]);
 assert(!restore_bus());
 r[0x929]=15; assert(restore_bus() && r[0x929]==15);
 r[0x929]=11;r[0x78]=0;stuck=1;assert(restore_bus());
 r[0x929]=11;r[0x92c]=7;stuck=0;emulate=1;r[0x78]=0;assert(!restore_bus() && r[0x78]==1 && r[0x929]==11 && r[0x92c]==7 && !r[0xdc]);
 emulate=2;r[0x78]=0;assert(restore_bus());puts("6 bus tests passed");
}
