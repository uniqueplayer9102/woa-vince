// SPDX-License-Identifier: MIT
/* Single-threaded SMD word packet model for ordinary host memory only. */
#ifndef VINCE_GPU32_SMD_RING_H
#define VINCE_GPU32_SMD_RING_H
#include <stddef.h>
#include <stdint.h>
#include <string.h>

struct smd_ring {
    uint8_t *data;
    size_t size, head, tail; /* Bytes in one direction. */
};

enum smd_result {
    SMD_OK = 0, SMD_INVALID = -1, SMD_FULL = -2,
    SMD_INCOMPLETE = -3, SMD_CORRUPT = -4, SMD_SHORT = -5
};
enum { SMD_HEADER_BYTES = 20 };

static inline int smd_valid(const struct smd_ring *r)
{
    return r && r->data && r->size >= 32 && r->size <= UINT32_MAX &&
           !(r->size & (r->size - 1)) && r->head < r->size &&
           r->tail < r->size && !((r->head | r->tail) & 3u);
}

static inline size_t smd_used(const struct smd_ring *r)
{
    return (r->head - r->tail) & (r->size - 1);
}

/* Private helpers. Both lengths and byte offsets have been checked. */
static inline void smd_copy_in(struct smd_ring *r, size_t pos,
                               const void *in, size_t n)
{
    size_t first = r->size - pos;
    if (first > n) first = n;
    memcpy(r->data + pos, in, first);
    if (first < n) memcpy(r->data, (const uint8_t *)in + first, n - first);
}

static inline void smd_copy_out(const struct smd_ring *r, size_t pos,
                                void *out, size_t n)
{
    size_t first = r->size - pos;
    if (first > n) first = n;
    memcpy(out, r->data + pos, first);
    if (first < n) memcpy((uint8_t *)out + first, r->data, n - first);
}

static inline int smd_push(struct smd_ring *r, const void *payload, size_t len)
{
    uint8_t hdr[SMD_HEADER_BYTES] = {0};
    if (!smd_valid(r) || !payload || !len || (len & 3u) ||
        len >= r->size - sizeof hdr)
        return SMD_INVALID;
    size_t mask = r->size - 1;
    if (len + sizeof hdr > mask - smd_used(r))
        return SMD_FULL;
    for (unsigned i = 0; i < 4; ++i)
        hdr[i] = (uint8_t)((uint32_t)len >> (8 * i));
    smd_copy_in(r, r->head, hdr, sizeof hdr);
    size_t pos = (r->head + sizeof hdr) & mask;
    smd_copy_in(r, pos, payload, len);
    r->head = (pos + len) & mask;
    return SMD_OK;
}

static inline int smd_pop(struct smd_ring *r, void *out, size_t capacity,
                          size_t *len)
{
    if (!smd_valid(r) || !out || !len) return SMD_INVALID;
    size_t avail = smd_used(r);
    if (avail < SMD_HEADER_BYTES) return SMD_INCOMPLETE;
    uint8_t hdr[4];
    smd_copy_out(r, r->tail, hdr, sizeof hdr);
    uint32_t n = 0;
    for (unsigned i = 0; i < 4; ++i)
        n |= (uint32_t)hdr[i] << (8 * i);
    if (!n || (n & 3u) || n >= r->size - SMD_HEADER_BYTES)
        return SMD_CORRUPT;
    if (n > avail - SMD_HEADER_BYTES) return SMD_INCOMPLETE;
    if (n > capacity) return SMD_SHORT;
    size_t mask = r->size - 1;
    size_t pos = (r->tail + SMD_HEADER_BYTES) & mask;
    smd_copy_out(r, pos, out, n);
    r->tail = (pos + n) & mask;
    *len = n;
    return SMD_OK;
}
#endif
