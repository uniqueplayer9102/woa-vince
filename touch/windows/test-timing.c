// SPDX-License-Identifier: MIT
#include <assert.h>
#include <stdint.h>
typedef uint64_t P;
typedef uint32_t U;
#include "timing.h"

int main(void)
{
	Timing t = {0};
	reset_window(&t, 1);
	assert(!t.samples && !t.gaps && !t.last);
	record(&t, 100, 104);
	assert(t.samples == 1 && !t.gaps && t.cost == 4);
	record(&t, 130, 133);
	record(&t, 146, 148);
	assert(t.samples == 3 && t.gaps == 2 && t.cost == 9);
	assert(t.intervals == 46 && t.longest == 30);
	reset_window(&t, 1);
	assert(!t.samples && !t.gaps && !t.cost && !t.intervals && !t.longest);
	record(&t, 156, 158);
	assert(t.gaps == 1 && t.intervals == 10 && t.longest == 10);
	reset_window(&t, 0);
	record(&t, 500, 501);
	assert(t.samples == 1 && t.cost == 1 && !t.gaps && !t.intervals && !t.longest);
	return 0;
}
