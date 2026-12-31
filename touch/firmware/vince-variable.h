/* SPDX-License-Identifier: GPL-2.0+ */
static __efi_runtime_data u16 touch_key[] = u"VinceTouch";
static __efi_runtime_data efi_guid_t touch_vendor =
	EFI_GUID(0x74168d18, 0x670d, 0x4d2a, 0x86, 0x3d, 0x69, 0xc4, 0x03, 0xe5, 0xa1, 0x82);

static __efi_runtime bool touch_match(const u16 *key, const efi_guid_t *vendor)
{
	if (!key || !vendor)
		return false;
	for (unsigned int i = 0; i < sizeof(touch_vendor); i++)
		if (((const u8 *)vendor)[i] != ((const u8 *)&touch_vendor)[i])
			return false;
	/* Stop at our terminator: a shorter key mismatches at its own NUL
	 * instead of reading past the caller's string. EFI variable names
	 * are NUL-terminated, so a match requires key[i] == 0 right after. */
	for (unsigned int i = 0; touch_key[i]; i++)
		if (key[i] != touch_key[i])
			return false;
	return !key[sizeof(touch_key) / sizeof(u16) - 1];
}

void vince_poll(u32 *status, u32 *x, u32 *y);

static __efi_runtime efi_status_t touch_get(u32 *attrs, efi_uintn_t *size, void *data)
{
	u32 sample[4];

	if (!size)
		return EFI_INVALID_PARAMETER;
	if (attrs)
		*attrs = EFI_VARIABLE_BOOTSERVICE_ACCESS | EFI_VARIABLE_RUNTIME_ACCESS;
	if (*size < sizeof(sample)) {
		*size = sizeof(sample);
		return EFI_BUFFER_TOO_SMALL;
	}
	if (!data)
		return EFI_INVALID_PARAMETER;
	*size = sizeof(sample);
	sample[0] = 1;
	sample[1] = 2;
	sample[2] = sample[3] = 0;
	vince_poll(&sample[1], &sample[2], &sample[3]);
	for (unsigned int i = 0; i < sizeof(sample); i++)
		((u8 *)data)[i] = ((u8 *)sample)[i];
	return EFI_SUCCESS;
}
