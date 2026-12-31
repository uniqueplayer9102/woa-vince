// SPDX-License-Identifier: MIT
#include <assert.h>
#include <stdio.h>
#include "smd_ring.h"

static void all_positions(void)
{
    uint8_t storage[1026], src[1024], dst[1024];
    for (size_t i = 0; i < sizeof src; ++i) src[i] = (uint8_t)(i * 67 + 3);
    for (size_t size = 32; size <= 1024; size *= 2) {
        for (size_t pos = 0; pos < size; pos += 4) {
            for (size_t n = 4; n <= size - 24; n += 4) {
                memset(storage, 0xaa, sizeof storage);
                struct smd_ring q = {storage+1, size, pos, pos};
                size_t len = 999;
                assert(smd_push(&q, src, n) == SMD_OK);
                assert(q.head == (pos+20+n)%size && q.tail == pos);
                for (size_t i = 0; i < 20; ++i) {
                    uint8_t expected = i < 4 ? (uint8_t)(n >> (8*i)) : 0;
                    assert(q.data[(pos+i)%size] == expected);
                }
                for (size_t i = 0; i < n; ++i)
                    assert(q.data[(pos+20+i)%size] == src[i]);
                assert(storage[0] == 0xaa && storage[size+1] == 0xaa);
                assert(smd_pop(&q, dst, n-1, &len) == SMD_SHORT);
                assert(q.tail == pos && len == 999);
                assert(smd_pop(&q, dst, n, &len) == SMD_OK);
                assert(q.head == q.tail && len == n && !memcmp(src, dst, n));
                assert(smd_pop(&q, dst, n, &len) == SMD_INCOMPLETE);
            }
        }
    }
}

int main(void)
{
    uint8_t fifo[64] = {0}, dst[64] = {0}, saved[64];
    struct smd_ring q = {fifo, sizeof fifo, 0, 0};
    size_t len = 123;
    all_positions();
    assert(smd_push(&q, dst, 44) == SMD_INVALID);
    assert(smd_push(&q, dst, SIZE_MAX-3) == SMD_INVALID);
    assert(smd_push(&q, dst, 3) == SMD_INVALID);
    assert(smd_push(&q, dst, 0) == SMD_INVALID);
    assert(smd_push(&q, NULL, 4) == SMD_INVALID);
    assert(smd_push(NULL, dst, 4) == SMD_INVALID);
    assert(smd_push(&q, "abcd", 4) == SMD_OK);
    assert(smd_push(&q, "1234567890abcdef", 16) == SMD_OK);
    memcpy(saved, fifo, sizeof fifo);
    assert(smd_push(&q, dst, 4) == SMD_FULL);
    assert(q.head == 60 && !memcmp(fifo, saved, sizeof fifo));
    assert(smd_pop(&q, dst, sizeof dst, &len) == SMD_OK);
    assert(len == 4 && !memcmp(dst, "abcd", 4));
    assert(smd_push(&q, "efgh", 4) == SMD_OK);
    assert(smd_pop(&q, dst, sizeof dst, &len) == SMD_OK);
    assert(len == 16 && !memcmp(dst, "1234567890abcdef", 16));
    assert(smd_pop(&q, dst, sizeof dst, &len) == SMD_OK);
    assert(len == 4 && !memcmp(dst, "efgh", 4));
    q.tail = 0;
    q.head = 16;
    assert(smd_pop(&q, dst, sizeof dst, &len) == SMD_INCOMPLETE);
    q.head = 20;
    memset(fifo, 0, sizeof fifo);
    assert(smd_pop(&q, dst, sizeof dst, &len) == SMD_CORRUPT);
    fifo[0] = 3;
    assert(smd_pop(&q, dst, sizeof dst, &len) == SMD_CORRUPT);
    fifo[0] = 4;
    assert(smd_pop(&q, dst, sizeof dst, &len) == SMD_INCOMPLETE);
    fifo[3] = 0x80;
    assert(smd_pop(&q, dst, sizeof dst, &len) == SMD_CORRUPT);
    assert(!q.tail && len == 4 && !memcmp(dst, "efgh", 4));
    q.head = 64;
    assert(smd_pop(&q, dst, sizeof dst, &len) == SMD_INVALID);
    q.head = 1;
    assert(smd_push(&q, dst, 4) == SMD_INVALID);
    q.head = 0;
    q.size = 48;
    assert(smd_push(&q, dst, 4) == SMD_INVALID);
    puts("SMD word FIFO tests passed");
}
