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
 if(off==4 && !stuck)v=0;
 if(off==0x92c && (v&1) && stuck!=2)v|=2;
 if(off==0x78 && v==1){r[0x929]=0;r[0x92c]=3;r[0xdc]=1;}
 if(off==0xe4 && !stuck) r[0xdc]&=~v;
 if(off==0x929)r[0xdc]=2;
 if(off==4 && !stuck)v=0;
 if(off==0x92c && (v&1) && stuck!=2)v|=2;
 if(off==0x78 && emulate){v=emulate==1?1:0;r[0xdc]=2;}
 if(off==0x93e && stuck==3)return;
 R(a)=v;
}
#define writew writel
#define writeb writel
#define SDHCI_HOST_CONTROL2 0x3e
#define SDHCI_PRESENT_STATE 0x24
static int bus_error(const char *s){puts(s);return -EIO;}
/* MSM8953 SDCC1 only. Use the 19.2 MHz XO, no other GCC branches.
 * See msm8953-mainline v6.11.1-r0 sdhci-msm.c low frequency feedback
 * clock selection. This only changes host timing, never EXT_CSD. */
#define SDCC_CMD ((u8 *)0x01842004UL)
static int slow_host(void)
{
    u32 cfg = readl(SDCC_CMD+4), vend = readl(HC+0x10c);
    u16 ctrl = readw(HC+SDHCI_HOST_CONTROL2);
    printf("Mux VEND %08x HC2 %04x DLL %08x\n",vend,ctrl,readl(HC+0x108));
    if (cfg != 0x205 || vend == ~0U || ctrl == 0xffff ||
        (readl(SDCC_CMD) & 1) || (readl(HC+SDHCI_PRESENT_STATE)&3))
        return bus_error("SDCC1 precheck");
    writew(0,HC+SDHCI_CLOCK_CONTROL);
    udelay(20);
    if (readw(HC+SDHCI_CLOCK_CONTROL)&5)
        return bus_error("clock stop");
    vend = (vend & ~((3U<<8) | BIT(1))) | (2U<<8);
    writel(vend,HC+0x10c);
    vend &= ~(15U<<18);
    writel(vend,HC+0x10c);
    if ((readl(HC+0x10c) ^ vend) & 0x3c0302)
        return bus_error("vendor mux");
    writel(1,SDCC_CMD+4); /* XO source 0, HID 1 = divide by one */
    writel(readl(SDCC_CMD)|1,SDCC_CMD);
    for (int i=0;i<1000 && (readl(SDCC_CMD)&1);i++)
        udelay(10);
    if ((readl(SDCC_CMD)&1) || readl(SDCC_CMD+4)!=1)
        return bus_error("XO update");
    writel(readl(HC+0x100)|BIT(30),HC+0x100);
    writel(readl(HC+0x100)|BIT(29),HC+0x100);
    writew(ctrl & ~7U,HC+SDHCI_HOST_CONTROL2);
    writew(1,HC+SDHCI_CLOCK_CONTROL);
    for (int i=0;i<1000 && !(readw(HC+SDHCI_CLOCK_CONTROL)&2);i++)
        udelay(10);
    if ((readw(HC+SDHCI_CLOCK_CONTROL)&3)!=3)
        return bus_error("XO stable");
    writew(5,HC+SDHCI_CLOCK_CONTROL);
    udelay(5000);
    printf("XO CFG %08x VEND %08x HC2 %04x CLK %04x\n",
           readl(SDCC_CMD+4),readl(HC+0x10c),readw(HC+0x3e),readw(HC+0x2c));
    if ((readw(HC+0x2c)&7)!=7 || (readw(HC+0x3e)&7) || readb(HC+0x29)!=11)
        return bus_error("XO readback");
    return 0;
}

#define SDHCI_HOST_CONTROL 0x28
#define SDHCI_CTRL_8BITBUS 32
#define SDHCI_CTRL_4BITBUS 2
#define SDHCI_CTRL_UHS_DDR50 4
/* The handoff uses 8-bit HS400. v14 restored command responses with
 * feedback clock timing but sampled data in SDR. Test DDR sampling on
 * the host alone, leaving the eMMC configuration untouched. */
static int ddr_data(void)
{
    u16 ctrl = readw(HC+SDHCI_HOST_CONTROL2);
    u8 bus = readb(HC+SDHCI_HOST_CONTROL);
    if ((bus & (SDHCI_CTRL_8BITBUS | SDHCI_CTRL_4BITBUS)) != SDHCI_CTRL_8BITBUS ||
        (ctrl & 7) || (readl(HC+SDHCI_PRESENT_STATE)&3) ||
        (readw(HC+SDHCI_CLOCK_CONTROL)&7)!=7 || readl(SDCC_CMD+4)!=1)
        return bus_error("DDR precheck");
    writew(1,HC+SDHCI_CLOCK_CONTROL);
    udelay(20);
    if ((readw(HC+SDHCI_CLOCK_CONTROL)&7)!=3)
        return bus_error("DDR stop");
    writew(ctrl | SDHCI_CTRL_UHS_DDR50,HC+SDHCI_HOST_CONTROL2);
    udelay(20);
    if (readw(HC+SDHCI_HOST_CONTROL2)!=(ctrl | SDHCI_CTRL_UHS_DDR50))
        return bus_error("DDR select");
    writew(5,HC+SDHCI_CLOCK_CONTROL);
    udelay(2000);
    printf("DDR HC %02x HC2 %04x CLK %04x STATE %08x\n",bus,
           readw(HC+0x3e),readw(HC+0x2c),readl(HC+0x24));
    if ((readw(HC+0x2c)&7)!=7 || readb(HC+0x29)!=11 ||
        (readl(HC+0x24)&3))
        return bus_error("DDR restart");
    return 0;
}

int main(void){
 r[8]=0x205;r[0xa0c]=0x358b1c;r[0x93e]=3;r[0x929]=11;r[0x92c]=7;
 assert(!slow_host());
 assert(ddr_data());
 r[0x928]=0x30;r[0x924]=2;assert(ddr_data());
 r[0x924]=0;stuck=3;assert(ddr_data() && r[0x92c]==3);
 stuck=0;r[0x92c]=7;assert(!ddr_data() && r[0x93e]==4 && r[0x92c]==7);
 puts("4 DDR tests passed");
}
