// SPDX-License-Identifier: MIT
/* Two ordinary host queues. No shared memory or device access. */
#include <assert.h>
#include <stdio.h>
#include "codec/rpm.h"
#include "ring/smd_ring.h"
#include "votes/votes.h"

enum reply { NORMAL, LATE, LOST, REJECT, BAD, RESTORE_LOST, LEASE_LOST };
static void simulate(enum reply fault, size_t start)
{
    uint8_t outgoing[128]={0}, incoming[128]={0}, buf[256];
    struct smd_ring tx={outgoing,sizeof outgoing,start,start};
    struct smd_ring rx={incoming,sizeof incoming,start,start};
    /* Fixture isolates CX active by pre-satisfying all other floors. */
    struct lease lease={.epoch=3,.owned=31,.known=31,
                        .base={0x40,0x180,8000000,8000000,1000}};
    struct transaction t={0};
    assert(begin_votes(&t,&lease,4,1000));
    for (unsigned step=0;step<2;step++) {
        struct change c;
        size_t n=0;
        assert(next_vote(&t,&lease,&c) && c.path==CX_ACTIVE);
        assert(c.target==(step?0x40u:0x80u) && c.id==step+1);
        assert(rpm32_cx(buf,sizeof buf,c.id,c.target)==40);
        assert(smd_push(&tx,buf,40)==SMD_OK);
        assert(smd_pop(&tx,buf,sizeof buf,&n)==SMD_OK && n==40);
        assert(rpm32_get(buf+8)==c.id && rpm32_get(buf+36)==c.target);
        uint8_t ack[32]={'r','e','q',0,12,0,0,0,'m','s','g','#',4,0,0,0,0,0,0,0,
                         'e','r','r',0,4,0,0,0,1,0,0,0};
        if (fault==LATE) {
            ack[16]=77;
            assert(!smd_push(&rx,ack,20));
        }
        ack[16]=(uint8_t)c.id;
        if (fault==REJECT) ack[4]=24;
        if (fault==BAD) ack[4]=0;
        if (fault!=LOST && !(step && fault==RESTORE_LOST))
            assert(!smd_push(&rx,ack,fault==REJECT?32:20));
        enum outcome result=AMBIGUOUS;
        for (int poll=0;poll<4;poll++) {
            int rc=smd_pop(&rx,buf,sizeof buf,&n);
            if (rc==SMD_INCOMPLETE) continue;
            assert(rc==SMD_OK);
            enum rpm32_status status=rpm32_ack(buf,n,c.id);
            if (status==RPM32_STALE) continue;
            /* An error alone does not prove that no change happened. */
            if (status==RPM32_OK) result=ACCEPTED;
            break;
        }
        if (fault==LEASE_LOST) lease.epoch++;
        assert(complete_vote(&t,&lease,c.id,result)==(fault!=LEASE_LOST));
        if (result==AMBIGUOUS || fault==LEASE_LOST) {
            assert(t.phase==UNCERTAIN && t.pending.id==c.id);
            assert(!next_vote(&t,&lease,&c));
            assert(!release_votes(&t,&lease,true));
            assert(fault!=NORMAL && fault!=LATE);
            return;
        }
        assert(!next_vote(&t,&lease,&c));
        if (!step) {
            assert(t.phase==HELD && !release_votes(&t,&lease,false));
            assert(release_votes(&t,&lease,true));
        }
    }
    assert((fault==NORMAL || fault==LATE) && t.phase==DONE);
    assert(!memcmp(t.current,lease.base,sizeof t.current));
}
int main(void)
{
    for (size_t start=0;start<128;start+=4)
        for (int fault=NORMAL;fault<=LEASE_LOST;fault++)
            simulate((enum reply)fault,start);
    puts("GPU32 simulated request/ack/restore: 224 cases passed");
}
