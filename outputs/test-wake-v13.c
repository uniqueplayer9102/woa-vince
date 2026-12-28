#include <stdio.h>
#include <assert.h>
#include <stdbool.h>
#include <errno.h>
#include <stdint.h>
typedef uint32_t u32;
#define HC 0
#define SDHCI_ARGUMENT 8
#define SDHCI_COMMAND 14
#define SDHCI_RESPONSE 16
#define SDHCI_PRESENT_STATE 36
static unsigned last,arg,state,seq;
static unsigned miss,irq,low;
#define SDHCI_INT_STATUS 48
#define SDHCI_INT_ERROR_MASK 0xffff8000
#define BIT(n) (1U<<(n))
#define udelay(n) ((void)0)
typedef unsigned long ulong;
static ulong get_timer(ulong start) {static ulong ticks;return ++ticks-start;}
static u32 readl(unsigned reg) {return reg==48?irq:low?0:BIT(20);}
static u32 readw(unsigned reg) { return last<<8; }
static int reset_lines(void) {return 0;}
static int card_cmd(unsigned cmd,u32 rca,u32 *reply) {
    assert(rca==2); seq=seq*100+cmd;
    if (state==5 && cmd==13) return -EIO;
    if (cmd==5) { assert(state==5);state=3;if(miss)return -EIO; }
    if (cmd==7) { assert(state==3);state=4; }
    *reply=(state<<9)|256;
    return 0;
}
static int resume_card(u32 last, u32 arg)
{
    bool asleep = last == 5 && (arg & 0xffff) == 0x8000;
    u32 rca = (asleep || last == 13 || last == 7) ? arg >> 16 : 0;
    u32 r1 = 0;

    if (!rca)
        rca = 2; /* Qualcomm LK default */
    if (readl(HC+SDHCI_PRESENT_STATE) & 3)
        if (reset_lines())
            return -EIO;
    if (asleep || card_cmd(13,rca,&r1)) {
        if (!asleep && reset_lines())
            return -EIO;
        int err = card_cmd(5,rca,&r1);
        if (err) {
            u32 irq = readl(HC+SDHCI_INT_STATUS);
            if ((irq & SDHCI_INT_ERROR_MASK) != 0x18000)
                return -EIO;
            /* A missed response need not imply a missed wake. Allow
             * the card to release DAT0 before resetting host lines. */
            udelay(20000);
            ulong start = get_timer(0);
            while (!(readl(HC+SDHCI_PRESENT_STATE) & BIT(20)))
                if (get_timer(start) >= 1000) {
                    puts("Wake: DAT0 still low\n");
                    return -EIO;
                }
            printf("Wake settled %08x\n",readl(HC+SDHCI_PRESENT_STATE));
            if (reset_lines())
                return -EIO;
        }
        udelay(2000);
        if (card_cmd(13,rca,&r1))
            return -EIO;
    }
    if (((r1 >> 9) & 15) == 3) {
        if (card_cmd(7,rca,&r1) || card_cmd(13,rca,&r1))
            return -EIO;
    }
    if ((r1 & 0x1f00) != 0x900 || (r1 & 0xfdffa080))
        return -EIO;
    puts("Card ready for reads\n");
    return 0;
}
int main(void) {
 last=5;arg=0x28000;state=5;assert(!resume_card(last,arg) && seq==5130713);
 last=7;arg=0;state=3;seq=0;assert(!resume_card(last,arg) && seq==130713);
 last=0;state=4;seq=0;assert(!resume_card(last,arg) && seq==13);
 last=0;state=5;seq=0;assert(!resume_card(last,arg) && seq==1305130713);
 last=0;state=1;seq=0;assert(resume_card(last,arg)!=0 && seq==13);
 last=5;arg=0x28000;miss=1;irq=0x18000;state=5;seq=0;assert(!resume_card(last,arg)&&seq==5130713);
 low=1;state=5;seq=0;assert(resume_card(last,arg)&&seq==5);
 low=0;irq=0x28000;state=5;seq=0;assert(resume_card(last,arg)&&seq==5);
 puts("8 mock cases passed");
}
