// SPDX-License-Identifier: MIT
#include <assert.h>
#include <stdint.h>
typedef uint32_t U;
#include "touchmap.h"

int main(void)
{
	/* Full-scale endpoints round to the absolute mouse range. */
	assert(touch_scale(0, TOUCH_XMAX) == 0);
	assert(touch_scale(TOUCH_XMAX, TOUCH_XMAX) == 65535);
	assert(touch_scale(0, TOUCH_YMAX) == 0);
	assert(touch_scale(TOUCH_YMAX, TOUCH_YMAX) == 65535);
	assert(touch_scale(540, TOUCH_XMAX) == 32798);
	assert(touch_scale(867, TOUCH_YMAX) == 26317);

	/* Only a complete, version-1, status-1, in-range sample is active. */
	U good[4] = {1, 1, 1079, 2159};
	assert(touch_active(16, good));
	U s[4] = {1, 1, 1080, 2159};
	assert(!touch_active(16, s));
	s[2] = 1079; s[3] = 2160;
	assert(!touch_active(16, s));
	s[3] = 2159; s[0] = 0;
	assert(!touch_active(16, s));
	s[0] = 1; s[1] = 2;
	assert(!touch_active(16, s));
	s[1] = 0;
	assert(!touch_active(16, s));
	s[1] = 1;
	assert(!touch_active(0, s));
	assert(!touch_active(12, s));
	assert(!touch_active(20, s));

	/* Documented delays: 10 ms contact, 16 ms after release, 30 ms when idle. */
	assert(touch_delay(1, 1, 0) == 10);
	assert(touch_delay(1, 1, 64) == 10);
	assert(touch_delay(1, 0, 0) == 16);
	assert(touch_delay(1, 0, 63) == 16);
	assert(touch_delay(1, 0, 64) == 30);
	assert(touch_delay(1, 0, 1000) == 30);
	assert(touch_delay(0, 1, 0) == 16);
	assert(touch_delay(0, 0, 64) == 16);
	return 0;
}
