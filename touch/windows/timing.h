// SPDX-License-Identifier: MIT
typedef struct { P last,intervals,longest,cost; U samples,gaps; } Timing;

static void record(Timing *t,P start,P end)
{
	if (t->last && start>=t->last) {
		P gap=start-t->last;
		if (t->intervals<=~gap) t->intervals+=gap;
		if (gap>t->longest) t->longest=gap;
		++t->gaps;
	}
	t->last=start;
	t->cost+=end-start;
	++t->samples;
}

static void reset_window(Timing *t,int continuous)
{
	if (!continuous) t->last=0;
	t->intervals=t->longest=t->cost=0;
	t->samples=t->gaps=0;
}