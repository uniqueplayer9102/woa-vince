/* SPDX-License-Identifier: MIT */
/* RPM v0 payloads only. No channel, register, or vote management. */
#ifndef VINCE_RPM32_H
#define VINCE_RPM32_H
#include <stddef.h>
#include <stdint.h>

enum rpm32_status { RPM32_OK, RPM32_INVALID, RPM32_STALE, RPM32_NACK };

static inline uint32_t rpm32_get(const uint8_t *p)
{
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 |
           (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

/* Serialize a synthetic active-state CX level from the saved GPU corner map. */
static inline int rpm32_cx(uint8_t *out, size_t cap, uint32_t id, uint32_t level)
{
    const uint32_t words[] = {
        0x00716572, 32, id, 0, 0x61706d73, 2, 12, 0x6c766c76, 4, level
    };
    if (!out || cap < sizeof words || !id || level < 0x40 ||
        level > 0x180 || (level & 63))
        return -1;
    for (size_t i = 0; i < sizeof words; i++)
        out[i] = (uint8_t)(words[i / 4] >> (8 * (i % 4)));
    return (int)sizeof words;
}

/* Require exactly one msg# and at most one err. An unknown field,
 * bad length, truncated padding or ambiguous ID cannot mean success. */
static inline enum rpm32_status rpm32_ack(const uint8_t *in, size_t len, uint32_t id)
{
    uint32_t seen = 0;
    int error = 0;
    if (!in || !id || len < 20 || len >= 256 || (len & 3) ||
        rpm32_get(in) != 0x00716572 || rpm32_get(in + 4) != len - 8)
        return RPM32_INVALID;
    for (size_t pos = 8; pos < len;) {
        if (len - pos < 8)
            return RPM32_INVALID;
        uint32_t type = rpm32_get(in + pos);
        uint32_t size = rpm32_get(in + pos + 4);
        pos += 8;
        if (!size || size > len - pos)
            return RPM32_INVALID;
        if (type == 0x2367736d) {
            if (seen || size != 4 || !(seen = rpm32_get(in + pos)))
                return RPM32_INVALID;
        } else if (type == 0x00727265 && !error) {
            error = 1;
        } else {
            return RPM32_INVALID;
        }
        pos += (size + 3u) & ~3u;
    }
    if (!seen)
        return RPM32_INVALID;
    if (seen != id)
        return RPM32_STALE;
    return error ? RPM32_NACK : RPM32_OK;
}
#endif
