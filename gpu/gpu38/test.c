// SPDX-License-Identifier: MIT
#include <assert.h>
#include <stdio.h>
#include "cx.h"

int main(void)
{
    const uint32_t smpa=0x61706d73, ldoa=0x616f646c;
    const unsigned keys[]={0x6e657773,0x7675,0x616d};
    const unsigned data[][3]={{1,925000,17},{1,1800000,100},{1,1225000,19}};
    struct cx38 c={.epoch=1}, out;
    for (unsigned i=0;i<3;i++)
        for (unsigned j=0;j<3;j++)
            assert(observe38(&c,1,true,0,i==2?smpa:ldoa,i==1?6:3,keys[j],data[i][j]));
    assert(!c.known[0] && !c.known[1]);
    assert(!project38(&c,1,4,false,&out));
    /* Even granting ownership hypothetically cannot fill missing values. */
    c.exclusive=c.synchronized=c.complete=true;
    assert(!project38(&c,1,4,false,&out));
    for (unsigned s=0;s<2;s++) {
        assert(observe38(&c,1,true,s,smpa,2,0x6c766c76,64));
        assert(observe38(&c,1,true,s,smpa,2,0x6c6676,256));
        assert(observe38(&c,1,true,s,smpa,2,0x6e657773,1));
    }
    unsigned cases=0;
    for (unsigned mask=0;mask<64;mask++) {
        struct cx38 copy=c;
        copy.known[0]=mask&7;
        copy.known[1]=mask>>3;
        assert(project38(&copy,1,4,false,&out)==(mask==63));
        if (mask!=63) assert(!out.epoch);
    }
    for (unsigned opp=0;opp<7;opp++)
        for (unsigned ao=0;ao<2;ao++)
            for (unsigned bits=0;bits<4;bits++) {
                for (unsigned s=0;s<2;s++)
                    c.value[s][LEVEL38]=(bits>>s)&1?384:16;
                assert(project38(&c,1,opp,ao,&out));
                for (unsigned s=0;s<2;s++) {
                    unsigned prior=c.value[s][LEVEL38];
                    unsigned expected=prior==384 || (s && ao)?prior:vince_policy[opp].cx_level;
                    assert(out.value[s][LEVEL38]==expected);
                    assert(out.value[s][FLOOR38]==256 && out.value[s][ENABLE38]==1);
                }
                cases++;
            }
    assert(!project38(&c,2,4,false,&out));
    assert(!project38(&c,1,7,false,&out));
    assert(!project38(&c,1,8,false,&out));
    for (unsigned bits=0;bits<7;bits++) {
        struct cx38 copy=c;
        copy.synchronized=bits&1;
        copy.complete=bits&2;
        copy.exclusive=bits&4;
        assert(!project38(&copy,1,4,false,&out));
    }
    for (unsigned i=0;i<5;i++) {
        struct cx38 copy=c;
        assert(!observe38(&copy,i==0?2:1,i!=1,i==2?2:0,smpa,2,
                          i==3?0x7675:0x6c766c76,i==4?999:64));
        assert(!copy.epoch && !project38(&copy,1,4,false,&out));
    }
    puts("GPU38 GPU37 replay: no SMPA2 evidence, active/sleep unknown");
    printf("GPU38 64 coverage masks, %u projections and invalidation tests passed\n",cases);
}
