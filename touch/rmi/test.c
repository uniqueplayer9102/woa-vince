#include <assert.h>
#include <stddef.h>
#include "vince_rmi.h"
int main(void)
{
	unsigned int x = 0, y = 0;
	unsigned char sample[] = {1, 0xd6, 1, 0x1c, 5, 0x49};
	assert(vince_decode(sample, 4, &x, &y) == 2);
	assert(vince_decode(sample, 6, &x, &y) == 1);
	assert(x == 470 && y == 1308);
	sample[0] = 0;
	assert(!vince_decode(sample, 6, &x, &y));
	assert(x == 470 && y == 1308);
	sample[0] = 2;
	assert(vince_decode(sample, 6, &x, &y) == 2);
	unsigned char edge[] = {1, 0x37, 4, 0x6f, 8};
	assert(vince_decode(edge, 5, &x, &y) == 1);
	assert(x == 1079 && y == 2159);
	edge[1]++;
	assert(vince_decode(edge, 5, &x, &y) == 2);
	edge[1]--;
	edge[3]++;
	assert(vince_decode(edge, 5, &x, &y) == 2);
	/* NULL/short inputs are "anything else" (2) and must not touch x/y. */
	assert(vince_decode(NULL, 6, &x, &y) == 2);
	assert(vince_decode(edge, 5, NULL, &y) == 2);
	assert(vince_decode(edge, 5, &x, NULL) == 2);
	assert(vince_decode(edge, 0, &x, &y) == 2);
	assert(vince_decode(edge, 4, &x, &y) == 2);
	assert(x == 1079 && y == 2159);
	/* Release (status 0) preserves last good coords even with stale junk. */
	edge[0] = 0; edge[1] = 0xff; edge[2] = 0xff; edge[3] = 0xff; edge[4] = 0xff;
	assert(vince_decode(edge, 5, &x, &y) == 0);
	assert(x == 1079 && y == 2159);
	/* Any other status byte is invalid (2) and preserves x/y. */
	for (unsigned int s = 2; s < 256; s += 51) {
		edge[0] = (unsigned char)s; edge[1] = 4; edge[2] = 1; edge[3] = 28; edge[4] = 5;
		assert(vince_decode(edge, 5, &x, &y) == 2);
		assert(x == 1079 && y == 2159);
	}
	/* Origin (0,0) with status 1 is a valid contact. */
	edge[0] = 1; edge[1] = 0; edge[2] = 0; edge[3] = 0; edge[4] = 0;
	assert(vince_decode(edge, 5, &x, &y) == 1);
	assert(x == 0 && y == 0);
	/* Extra trailing bytes (full 6-byte report) are ignored. */
	edge[1] = 0xd6; edge[2] = 1; edge[3] = 0x1c; edge[4] = 5;
	{
		unsigned char full[] = {1, 0xd6, 1, 0x1c, 5, 0x49};
		assert(vince_decode(full, 6, &x, &y) == 1);
		assert(x == 470 && y == 1308);
	}
}
