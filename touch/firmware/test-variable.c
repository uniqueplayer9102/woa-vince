/* SPDX-License-Identifier: GPL-2.0+ */
/* Host test for vince-variable.h: minimal EFI stubs + stub vince_poll. */
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uintptr_t efi_uintn_t;
typedef uintptr_t efi_status_t;

#define __efi_runtime_data
#define __efi_runtime

#define EFI_SUCCESS ((efi_status_t)0)
#define EFI_INVALID_PARAMETER ((efi_status_t)2)
#define EFI_BUFFER_TOO_SMALL ((efi_status_t)5)

#define EFI_VARIABLE_BOOTSERVICE_ACCESS ((u32)0x00000002)
#define EFI_VARIABLE_RUNTIME_ACCESS ((u32)0x80000000)

typedef struct {
	uint32_t data1;
	uint16_t data2;
	uint16_t data3;
	uint8_t data4[8];
} efi_guid_t;

#define EFI_GUID(a, b, c, d, e, f, g, h, i, j, k) \
	((efi_guid_t){(a), (b), (c), {(d), (e), (f), (g), (h), (i), (j), (k)}})

#include "vince-variable.h"

/* Stub panel: one valid contact at (470, 1308). */
void vince_poll(u32 *status, u32 *x, u32 *y)
{
	*status = 1;
	*x = 470;
	*y = 1308;
}

int main(void)
{
	static const u16 exact[] = u"VinceTouch";
	static const u16 shorter[] = u"Vince";
	static const u16 longer[] = u"VinceTouchX";
	static const u16 wrong_case[] = u"vinceTouch";
	efi_guid_t guid = touch_vendor;
	efi_guid_t bad_guid = touch_vendor;
	u32 attrs = 0;
	efi_uintn_t size;
	u32 out[4];

	((u8 *)&bad_guid)[15] ^= 1;

	/* touch_match: exact key + GUID matches. */
	assert(touch_match(exact, &guid));
	/* Shorter key must not match (and must not read past its NUL). */
	assert(!touch_match(shorter, &guid));
	/* Longer key must not match. */
	assert(!touch_match(longer, &guid));
	/* Case differs. */
	assert(!touch_match(wrong_case, &guid));
	/* Wrong GUID, NULL key, NULL GUID. */
	assert(!touch_match(exact, &bad_guid));
	assert(!touch_match(NULL, &guid));
	assert(!touch_match(exact, NULL));

	/* touch_get: NULL size. */
	assert(touch_get(&attrs, NULL, out) == EFI_INVALID_PARAMETER);

	/* touch_get: size too small -> BUFFER_TOO_SMALL, *size = 16. */
	size = 0;
	assert(touch_get(&attrs, &size, NULL) == EFI_BUFFER_TOO_SMALL);
	assert(size == 16);
	size = 15;
	assert(touch_get(&attrs, &size, out) == EFI_BUFFER_TOO_SMALL);
	assert(size == 16);

	/* touch_get: size ok but NULL data. */
	size = 16;
	assert(touch_get(&attrs, &size, NULL) == EFI_INVALID_PARAMETER);

	/* touch_get: success writes [1, status, x, y] and attrs. */
	size = 16;
	attrs = 0;
	out[0] = out[1] = out[2] = out[3] = 0;
	assert(touch_get(&attrs, &size, out) == EFI_SUCCESS);
	assert(size == 16);
	assert(attrs == (EFI_VARIABLE_BOOTSERVICE_ACCESS |
			 EFI_VARIABLE_RUNTIME_ACCESS));
	assert(out[0] == 1);
	assert(out[1] == 1); /* status from stub vince_poll */
	assert(out[2] == 470);
	assert(out[3] == 1308);
	assert(((u8 *)out)[0] == 1);
	assert(((u8 *)out)[8] == 0xd6 && ((u8 *)out)[9] == 0x01);
	assert(((u8 *)out)[12] == 0x1c && ((u8 *)out)[13] == 0x05);

	/* touch_get: attrs NULL is allowed; oversized buffer reports 16. */
	size = 64;
	assert(touch_get(NULL, &size, out) == EFI_SUCCESS);
	assert(size == 16);
	assert(out[2] == 470 && out[3] == 1308);
	return 0;
}
