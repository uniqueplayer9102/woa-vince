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

#include <string.h>
int main(void){
 for(int i=0;i<4;i++){
  memset(r,0,sizeof(r));stuck=i<3?i:0;
  r[8]=i==3?0:0x205;r[0xa0c]=0x358b1c;r[0x93e]=3;r[0x929]=11;r[0x92c]=7;
  if(i==2)stuck=0;
  if(i==2)r[0x924]=1;
  if(!i){assert(!slow_host());assert(r[8]==1 && r[0x92c]==7 && !r[0x93e]);}
  else assert(slow_host());
 }
 puts("4 clock tests passed");
}
