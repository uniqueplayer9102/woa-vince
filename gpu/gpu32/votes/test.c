// SPDX-License-Identifier: MIT
#include "votes.h"
#include <assert.h>
#include <stdio.h>

static const struct lease fixture = {7,31,31,{16,16,100,100,1}};
static void exercise(unsigned level, unsigned skip, unsigned fail)
{
    struct lease l=fixture;
    struct transaction t={0};
    struct change c;
    unsigned seen=0;
    for(unsigned i=0;i<VOTE_COUNT;i++)
        if(skip&(1u<<i)) l.base[i]=i<=CX_SLEEP ? 0x180u : 9000000u;
    assert(begin_votes(&t,&l,level,1000));
    assert(!begin_votes(&t,&l,level,1000));
    while (t.phase==ACQUIRING && next_vote(&t,&l,&c)) {
        assert(!(skip&(1u<<c.path)));
        assert(!(seen&(1u<<c.path)));
        assert(c.target>l.base[c.path]);
        assert(!next_vote(&t,&l,&c));
        assert(!complete_vote(&t,&l,c.id+1,ACCEPTED));
        bool reject = c.path==fail;
        if(!reject) seen |= 1u<<c.path;
        assert(complete_vote(&t,&l,c.id,reject ? DEFINITELY_UNAPPLIED : ACCEPTED));
        assert(!complete_vote(&t,&l,c.id,ACCEPTED));
    }
    if(t.phase==HELD) {
        assert(seen==(31u^skip));
        assert(!release_votes(&t,&l,false));
        assert(release_votes(&t,&l,true));
    }
    while (next_vote(&t,&l,&c)) {
        assert(seen&(1u<<c.path));
        assert(!(seen>>(c.path+1)));
        assert(c.target==l.base[c.path]);
        seen ^= 1u<<c.path;
        assert(complete_vote(&t,&l,c.id,ACCEPTED));
    }
    assert(!seen && t.phase==DONE && !t.depth);
    for(unsigned i=0;i<VOTE_COUNT;i++) assert(t.current[i]==l.base[i]);
}
int main(void)
{
    struct transaction t={0};
    struct lease l=fixture;
    struct change c;
    assert(vince_policy[4].cx_level==0x80 && vince_policy[4].peak_kbps==3379200);
    assert(!begin_votes(&t,&l,7,100));
    assert(!begin_votes(&t,&l,8,100));
    assert(!begin_votes(&t,&l,4,0));
    l.known=15;
    assert(!begin_votes(&t,&l,4,100));
    l=fixture;
    l.owned=30;
    assert(!begin_votes(&t,&l,4,100));
    for(unsigned level=0;level<7;level++)
        for(unsigned skip=0;skip<32;skip++)
            for(unsigned fail=0;fail<=5;fail++) exercise(level,skip,fail);
    for(unsigned fault=0;fault<4;fault++) {
        l=fixture;
        t=(struct transaction){0};
        assert(begin_votes(&t,&l,4,100));
        assert(next_vote(&t,&l,&c));
        if(fault==0) l.epoch++;
        if(fault==1) l.base[DDR_SLEEP]++;
        if(fault==2) assert(complete_vote(&t,&l,c.id,AMBIGUOUS));
        else if(fault==3) {
            assert(complete_vote(&t,&l,c.id,ACCEPTED));
            assert(next_vote(&t,&l,&c));
            assert(complete_vote(&t,&l,c.id,DEFINITELY_UNAPPLIED));
            assert(next_vote(&t,&l,&c));
            assert(complete_vote(&t,&l,c.id,DEFINITELY_UNAPPLIED));
        } else assert(!complete_vote(&t,&l,c.id,ACCEPTED));
        assert(t.phase==UNCERTAIN && t.pending.id==c.id);
        assert(!next_vote(&t,&l,&c));
    }
    puts("GPU32 vote simulation: 1344 combinations plus fault tests passed");
}
