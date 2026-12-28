#include <assert.h>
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
}
