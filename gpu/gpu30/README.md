# GPU30 on Vince

The temporary image uses the verified GPU29 WinPE media unchanged. It adds a [clock controller snapshot](power/README.md) after the eMMC file checks. Photograph the lower half of the display during the 25 second pause. The two flag masks use bit 0 for the first row and bit 8 for the last. Changed bits identify unequal raw values. If it hangs, record the last visible line. The GPU29 labels and missing-driver result in WinPE remain expected.

No GPU register access, clock changes or driver deployment are part of this test. The [KMDF resource driver](driver/README.md) and [software reference renderer](render/README.md) are separate development tracks. Only a future hardware submission with traceable completion and readback can demonstrate acceleration.

## Handset result

After VINCE READ PASS, both pre-Windows samples showed flags 0x1ff with changed mask 0x000. CX and GX reported power off and software collapse requested. The GX clamp was asserted. All six branch clocks reported CLK_OFF with their enable bits clear. See [the decoder test](power/test_gcc30.c) for the photo transcription. This observation applies to the bootloader interval only.

Keep direct GPU reads disabled. Trace the regulator supply, root clock and interconnect dependencies before attempting a controlled power transition.

## Reproduction

From work/vince-gpu in the ARM64 cross environment, set upstream to a local U-Boot checkout at e50b1e8715011def8aff1588081a2649a2c6cd47 and base to the media directory. Use a fresh output path. The GPU29 input directory must contain gpu29.patch bound to the installed GPU29 WIM.

```bash
set -e
for f in test_snapshot power/test_gcc30 driver/test; do
    cc -std=c11 -Wall -Wextra -Werror -Igpu30/power "gpu30/$f.c" -o build/check30
    build/check30
done
(cd gpu30/render && python3 -B -m unittest && MESA_SHADER_CACHE_DISABLE=true python3 -B mesa_test.py)
bash gpu30/build.sh "$repo" "$upstream" "$base/gpu29" "$POS/work/ios-rebivincek/vince/prebuilt/stock-appended.dtb" "$base/gpu30-new"
```

The local GPU30 image has SHA-256 d543037c797c0af7f18fc487068d015485be312af9ee922dbc0b8d3333652033. It expects GPU29 boot.wim with SHA-256 3abb9e9d0e5f2653616c4ce5c7e3e533fed1526eeb957393c38eab2d3616f32d. Use temporary Fastboot boot only. To return to GPU29 use its original temporary image with the same WIM.
