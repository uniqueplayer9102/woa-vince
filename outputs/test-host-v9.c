#include <stdint.h>
#include <assert.h>
#include <stdio.h>
#include <errno.h>
typedef uint32_t u32;
#define BIT(n) (1U<<(n))
static u32 reg, writes, stuck;
static u32 readl(void *p){assert((uintptr_t)p==0x07824078);return reg;}
static void writel(u32 v,void *p){assert((uintptr_t)p==0x07824078);writes++;if(!stuck)reg=v;}
static void udelay(unsigned n){assert(n==1000);}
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
    printf("MCI HC_MODE %08x -> %08x\n", before, after);
    return after == (before | BIT(0)) ? 0 : -EIO;
}
int main(void) {
 reg=0x2000;assert(!restore_host_mode() && reg==0x2001 && writes==1);
 assert(!restore_host_mode() && writes==1);
 reg=~0U;assert(restore_host_mode() && writes==1);
 reg=0;stuck=1;assert(restore_host_mode() && writes==2);
 puts("4 mode tests passed");
}
