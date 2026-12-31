# GPU30 offscreen readback

Run from this folder using Python 3. The optional Mesa test uses WSL with libEGL, libGL and the Mesa software renderer. It draws both scenes through desktop OpenGL and compares every pixel against the integer reference. The host test uses no graphics libraries.

```sh
python3 -B test_readback.py
MESA_SHADER_CACHE_DISABLE=true python3 -B mesa_test.py
```

Both scenes passed on WSL llvmpipe (LLVM 21.1.8). This checks the reference against independent software rasterization. No commands have been submitted to the Adreno 506.

## Capture contract

Use a dedicated 64 × 48 offscreen image with linear RGBA8 UNORM pixels in R, G, B, A byte order. Coordinates start at the top left and increase right and down. Use one sample per pixel, full viewport and scissor, all color channels enabled. Disable blending, culling, depth, stencil, dithering and sRGB conversion.

1. Clear to bytes `19 32 53 FF`. Capture the clear before drawing.
2. Draw a solid triangle with screen-space vertices (8, 8), (56, 8), (8, 40) and bytes `F6 AB 32 FF`. Pixel centers are at half integers. No center lands on an edge. Exactly 768 of 3,072 pixels change.
3. For each capture, resolve or copy to linear staging storage, wait for completion and ensure CPU cache visibility before exporting. Normalize bottom-up output if needed. Keep all rows including final row padding. Exclude any leading allocation offset. The file has no header.

```sh
python3 -B readback.py clear clear.rgba
python3 -B readback.py triangle triangle.rgba --pitch 256
```

Pitch is in bytes and defaults to 256. The comparator ignores padding and rejects size errors. A mismatch reports the count and first coordinate with expected and actual bytes. Use separate submission and completion evidence to establish which backend produced a capture. The physical display framebuffer has a different layout.
