/* SPDX-License-Identifier: GPL-2.0+ */
#ifndef VINCE_RMI_H
#define VINCE_RMI_H
/* First slot only. Ignore pressure and width. Preserve last good position
 * for release, including when the controller leaves stale coordinates. */
static inline unsigned int vince_decode(const unsigned char *p, unsigned int n,
					 unsigned int *x, unsigned int *y)
{
	unsigned int a, b;

	if (!p || n < 5 || !x || !y)
		return 2;
	if (!p[0])
		return 0;
	a = p[1] | (p[2] << 8);
	b = p[3] | (p[4] << 8);
	if (p[0] != 1 || a > 1079 || b > 2159)
		return 2;
	*x = a;
	*y = b;
	return 1;
}
#endif
