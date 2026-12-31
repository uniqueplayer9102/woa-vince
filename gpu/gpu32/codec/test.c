/* SPDX-License-Identifier: MIT */
#include "rpm.h"
#include <assert.h>
#include <string.h>
#ifdef RPM32_WITH_RING
#include "../ring/smd_ring.h"
#endif

int main(void)
{
    const uint32_t id = 0x89abcdef;
    const uint8_t req[] = {
        'r','e','q',0, 32,0,0,0, 0xef,0xcd,0xab,0x89, 0,0,0,0,
        's','m','p','a', 2,0,0,0, 12,0,0,0, 'v','l','v','l',
        4,0,0,0, 0x80,0,0,0
    };
    const uint8_t ack[] = {
        'r','e','q',0, 12,0,0,0, 'm','s','g','#', 4,0,0,0, 0xef,0xcd,0xab,0x89
    };
    const uint8_t err[] = {'e','r','r',0, 3,0,0,0, 'b','a','d',0};
    uint8_t buf[257] = {0};
    uint8_t *b = buf+1;
    assert(rpm32_cx(NULL,40,id,0x80)<0);
    assert(rpm32_cx(b,40,0,0x80)<0);
    for (size_t i=0; i<40; i++) assert(rpm32_cx(b,i,id,0x80)<0);
    for (size_t i=0; i<sizeof buf; i++) assert(buf[i]==0);
    for (unsigned i=0; i<512; i++) {
        const int want = i==64 || i==128 || i==192 || i==256 || i==320 || i==384;
        assert(rpm32_cx(b,40,id,i)==(want ? 40 : -1));
        if (want) assert(rpm32_get(b+36)==i);
    }
    assert(rpm32_cx(b,40,id,0x80)==40 && !memcmp(b,req,40));
    assert(buf[0]==0 && buf[41]==0);
    assert(rpm32_ack(b,40,id)==RPM32_INVALID);
    assert(rpm32_ack(NULL,20,id)==RPM32_INVALID);
    assert(rpm32_ack(ack,20,0)==RPM32_INVALID);
    assert(rpm32_ack(ack,20,id)==RPM32_OK);
    assert(rpm32_ack(ack,20,id+1)==RPM32_STALE);
    for (size_t i=0; i<20; i++) {
        assert(rpm32_ack(ack,i,id)==RPM32_INVALID);
        for (int j=0; j<8; j++) {
            memcpy(b,ack,20);
            b[i]^=(uint8_t)(1u<<j);
            assert(rpm32_ack(b,20,id)!=RPM32_OK);
        }
    }
    memcpy(b,ack,20);
    memset(b+16,0,4);
    assert(rpm32_ack(b,20,id)==RPM32_INVALID);
    memcpy(b,ack,20);
    for (size_t i=21;i<=256;i++) assert(rpm32_ack(b,i,id)==RPM32_INVALID);
    b[4]=24;
    memcpy(b+20,err,12);
    assert(rpm32_ack(b,32,id)==RPM32_NACK);
    assert(rpm32_ack(b,32,id+1)==RPM32_STALE);
    memset(b+24,0xff,4);
    assert(rpm32_ack(b,32,id)==RPM32_INVALID);
    memcpy(b+20,ack+8,12);
    assert(rpm32_ack(b,32,id)==RPM32_INVALID);
    memcpy(b+8,err,12);
    assert(rpm32_ack(b,32,id)==RPM32_NACK);
    b[4]=12;
    assert(rpm32_ack(b,20,id)==RPM32_INVALID);
    b[4]=28;
    assert(rpm32_ack(b,36,id)==RPM32_INVALID);
#ifdef RPM32_WITH_RING
    uint8_t storage[128] = {0};
    struct smd_ring ring = {storage, sizeof storage, 108, 108};
    size_t n=0;
    assert(rpm32_cx(b,40,id,0x80)==40);
    assert(!smd_push(&ring,b,40));
    assert(!smd_push(&ring,ack,20));
    assert(!smd_pop(&ring,b,256,&n) && n==40 && !memcmp(b,req,n));
    assert(!smd_pop(&ring,b,256,&n) && rpm32_ack(b,n,id)==RPM32_OK);
#endif
    return 0;
}
