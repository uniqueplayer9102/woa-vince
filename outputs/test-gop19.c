#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
typedef unsigned char u8;
typedef unsigned u32;
typedef size_t efi_uintn_t;
typedef int efi_status_t;
struct efi_gop {int unused;};
struct efi_gop_pixel {u8 blue,green,red,reserved;};
#define EFIAPI
#define EFI_ENTRY(...)
#define EFI_EXIT(x) (x)
enum {EFI_SUCCESS,EFI_INVALID_PARAMETER,EFI_UNSUPPORTED};
enum {EFI_BLT_VIDEO_FILL,EFI_BLT_VIDEO_TO_BLT_BUFFER,EFI_BLT_BUFFER_TO_VIDEO,EFI_BLT_VIDEO_TO_VIDEO};
static u8 *VINCE_FB = (u8 *)0x90001000UL;
static unsigned int vince_cpp = 3;
#define VINCE_WIDTH 1080
#define VINCE_HEIGHT 2160
#define VINCE_PITCH (VINCE_WIDTH * vince_cpp)
#define VINCE_BLT_ONLY 3 /* EFI_GRAPHICS_PIXEL_FORMAT.PixelBltOnly */

static efi_status_t EFIAPI vince_set_mode(struct efi_gop *this, u32 mode)
{
	EFI_ENTRY("%p, %x", this, mode);

	if (!this)
		return EFI_EXIT(EFI_INVALID_PARAMETER);
	if (mode)
		return EFI_EXIT(EFI_UNSUPPORTED);

	memset(VINCE_FB, 0, VINCE_PITCH * VINCE_HEIGHT);
	return EFI_EXIT(EFI_SUCCESS);
}

/* Check the byte interval of the supplied pixel rectangle before indexing. */
static bool vince_buffer_valid(struct efi_gop_pixel *buf, size_t x, size_t y,
			       size_t w, size_t h, size_t pitch)
{
	size_t last, end;

	if (pitch < w * sizeof(*buf) || x > pitch / sizeof(*buf) - w)
		return false;
	if (__builtin_add_overflow(y, h - 1, &last) ||
	    __builtin_mul_overflow(last, pitch, &end) ||
	    __builtin_add_overflow(end, (x + w) * sizeof(*buf), &end))
		return false;
	return (uintptr_t)buf <= ~(uintptr_t)0 - (end - 1);
}

static efi_status_t EFIAPI vince_blt(struct efi_gop *this,
				     struct efi_gop_pixel *buf, u32 op,
				     efi_uintn_t sx, efi_uintn_t sy,
				     efi_uintn_t dx, efi_uintn_t dy,
				     efi_uintn_t w, efi_uintn_t h,
				     efi_uintn_t delta)
{
	size_t row, x;

	EFI_ENTRY("%p, %p, %u", this, buf, op);
	if (!this || op > EFI_BLT_VIDEO_TO_VIDEO ||
	    (!buf && op != EFI_BLT_VIDEO_TO_VIDEO) ||
	    !w || !h || w > VINCE_WIDTH || h > VINCE_HEIGHT)
		return EFI_EXIT(EFI_INVALID_PARAMETER);

	if ((op == EFI_BLT_VIDEO_TO_VIDEO || op == EFI_BLT_VIDEO_TO_BLT_BUFFER) &&
	    (sx > VINCE_WIDTH - w || sy > VINCE_HEIGHT - h))
		return EFI_EXIT(EFI_INVALID_PARAMETER);
	if (op != EFI_BLT_VIDEO_TO_BLT_BUFFER &&
	    (dx > VINCE_WIDTH - w || dy > VINCE_HEIGHT - h))
		return EFI_EXIT(EFI_INVALID_PARAMETER);

	if (!delta)
		delta = w * sizeof(*buf);
	if (op == EFI_BLT_VIDEO_TO_BLT_BUFFER &&
	    !vince_buffer_valid(buf, dx, dy, w, h, delta))
		return EFI_EXIT(EFI_INVALID_PARAMETER);
	if (op == EFI_BLT_BUFFER_TO_VIDEO &&
	    !vince_buffer_valid(buf, sx, sy, w, h, delta))
		return EFI_EXIT(EFI_INVALID_PARAMETER);

	for (row = 0; row < h; row++) {
		struct efi_gop_pixel *pixels;
		u8 *line;

		if (op == EFI_BLT_VIDEO_TO_VIDEO) {
			/* Copy bottom-up for downward moves, including overlap. */
			size_t i = dy > sy ? h - 1 - row : row;

			memmove(VINCE_FB + (dy + i) * VINCE_PITCH + dx * vince_cpp,
				VINCE_FB + (sy + i) * VINCE_PITCH + sx * vince_cpp, w * vince_cpp);
			continue;
		}
		if (op == EFI_BLT_VIDEO_TO_BLT_BUFFER) {
			line = VINCE_FB + (sy + row) * VINCE_PITCH + sx * vince_cpp;
			pixels = (void *)((u8 *)buf + (dy + row) * delta);
			for (x = 0; x < w; x++) {
				pixels[dx + x].blue = *line++;
				pixels[dx + x].green = *line++;
				pixels[dx + x].red = *line++;
				pixels[dx + x].reserved = 0;
				if (vince_cpp == 4) line++;
			}
			continue;
		}
		line = VINCE_FB + (dy + row) * VINCE_PITCH + dx * vince_cpp;
		pixels = buf;
		if (op == EFI_BLT_BUFFER_TO_VIDEO)
			pixels = (void *)((u8 *)buf + (sy + row) * delta +
					  sx * sizeof(*buf));
		for (x = 0; x < w; x++) {
			*line++ = pixels->blue;
			*line++ = pixels->green;
			*line++ = pixels->red;
			if (vince_cpp == 4) *line++ = 0;
			if (op != EFI_BLT_VIDEO_FILL)
				pixels++;
		}
	}
	return EFI_EXIT(EFI_SUCCESS);
}

int main(void){
 struct efi_gop g={0};
 for(vince_cpp=3;vince_cpp<=4;vince_cpp++){
 VINCE_FB=malloc(VINCE_PITCH*2160);
 struct efi_gop_pixel p[2]={{1,2,3,4},{5,6,7,8}},q[2];
 assert(!vince_set_mode(&g,0));
 assert(!vince_blt(&g,p,0,0,0,0,0,1080,2160,0));
 assert(!vince_blt(&g,p,2,0,0,1078,2157,2,1,0));
 assert(!vince_blt(&g,NULL,3,1078,2157,1078,2158,2,2,0));
 assert(!vince_blt(&g,q,1,1078,2158,0,0,2,1,0));
 assert(q[1].red==7 && q[0].green==2 && !q[1].reserved);
 assert(!vince_blt(&g,q,1,1078,2159,0,0,2,1,0));
 assert(q[1].red==3 && q[1].blue==1);
 assert(vince_blt(&g,p,2,0,0,1079,2159,2,1,0));
 free(VINCE_FB);
 }}
