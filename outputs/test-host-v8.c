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
static u32 readl(unsigned reg) { return reg==8?arg:0; }
static u32 readw(unsigned reg) { return last<<8; }
static int reset_lines(void) {return 0;}
static int card_cmd(unsigned cmd,u32 rca,u32 *reply) {
    assert(rca==2); seq=seq*100+cmd;
    if (state==5 && cmd==13) return -EIO;
    if (cmd==5) { assert(state==5);state=3; }
    if (cmd==7) { assert(state==3);state=4; }
    *reply=(state<<9)|256;
    return 0;
}
static int resume_card(void)
{
    u32 arg = readl(HC+SDHCI_ARGUMENT);
    u32 last = (readw(HC+SDHCI_COMMAND) >> 8) & 63;
    bool asleep = last == 5 && (arg & 0xffff) == 0x8000;
    u32 rca = (asleep || last == 13 || last == 7) ? arg >> 16 : 0;
    u32 r1 = 0;
    printf("LK CMD%u ARG %08x R1 %08x\n",last,arg,readl(HC+SDHCI_RESPONSE));
    if (!rca)
        rca = 2; /* Qualcomm LK default */
    if (readl(HC+SDHCI_PRESENT_STATE) & 3)
        if (reset_lines())
            return -EIO;
    if (asleep) {
        if (card_cmd(5,rca,&r1) || card_cmd(13,rca,&r1))
            return -EIO;
    } else if (card_cmd(13,rca,&r1)) {
        /* Some LK versions clear the command register at handoff. */
        if (reset_lines() || card_cmd(5,rca,&r1) || card_cmd(13,rca,&r1))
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
 last=5;arg=0x28000;state=5;assert(!resume_card() && seq==5130713);
 last=7;arg=0;state=3;seq=0;assert(!resume_card() && seq==130713);
 last=0;state=4;seq=0;assert(!resume_card() && seq==13);
 last=0;state=5;seq=0;assert(!resume_card() && seq==1305130713);
 last=0;state=1;seq=0;assert(resume_card()!=0 && seq==13);
 puts("5 mock cases passed");
}
