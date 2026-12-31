// SPDX-License-Identifier: MIT
/* Pure touch sample decision and poll timing. Included by bridge.c (freestanding
 * ARM64) and touch/windows/test-touchmap.c (host cc). Callers define U. */
#ifndef TOUCHMAP_H
#define TOUCHMAP_H
#define TOUCH_XMAX 1079u
#define TOUCH_YMAX 2159u
#define TOUCH_FULL 65535u
#define TOUCH_FIXED 16u
#define TOUCH_CONTACT 10u
#define TOUCH_IDLE 30u
#define TOUCH_IDLE_SAMPLES 64u

static U touch_scale(U v,U max)
{
	return (v*TOUCH_FULL+max/2)/max;
}

/* A fresh firmware sample: n bytes returned, s[0] version, s[1] status, s[2..3] x,y. */
static int touch_active(U n,const U *s)
{
	return n==16 && s[0]==1 && s[1]==1 && s[2]<=TOUCH_XMAX && s[3]<=TOUCH_YMAX;
}

/* Requested delay after a completed poll. Idle counts consecutive inactive polls. */
static U touch_delay(int adaptive,int active,U idle)
{
	if (!adaptive) return TOUCH_FIXED;
	return active ? TOUCH_CONTACT : idle>=TOUCH_IDLE_SAMPLES ? TOUCH_IDLE : TOUCH_FIXED;
}
#endif
