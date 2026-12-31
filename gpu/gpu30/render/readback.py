"""GPU30 offscreen reference and byte-exact readback comparison."""
import argparse
from pathlib import Path

WIDTH, HEIGHT = 64, 48
PITCH = WIDTH * 4
BACKGROUND = bytes.fromhex("193253ff")
FOREGROUND = bytes.fromhex("f6ab32ff")
CASES = ("clear", "triangle")


def reference(case):
    if case not in CASES:
        raise ValueError("unknown scene")
    # The diagonal is 2x + 3y = 136. Double the pixel centers to avoid floats.
    return b"".join(
        FOREGROUND if case == "triangle" and x >= 8 and y >= 8
        and 2 * (2*x+1) + 3 * (2*y+1) < 272 else BACKGROUND
        for y in range(HEIGHT) for x in range(WIDTH)
    )


def check(case, data, pitch=PITCH):
    if pitch < PITCH or pitch % 4:
        raise ValueError("pitch must be at least 256 bytes and divisible by four")
    if len(data) != pitch * HEIGHT:
        raise ValueError(f"expected {pitch * HEIGHT} bytes, got {len(data)}")
    expected = reference(case)
    mismatches = 0
    for y in range(HEIGHT):
        for x in range(WIDTH):
            offset = y * pitch + x * 4
            index = y * PITCH + x * 4
            actual = data[offset:offset+4]
            wanted = expected[index:index+4]
            if actual != wanted:
                if not mismatches:
                    first = f"({x},{y}) expected {wanted.hex()}, got {actual.hex()}"
                mismatches += 1
    if mismatches:
        raise ValueError(f"{mismatches} pixels differ, first at {first}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("case", choices=CASES)
    parser.add_argument("capture", type=Path)
    parser.add_argument("--pitch", type=int, default=PITCH)
    args = parser.parse_args()
    try:
        check(args.case, args.capture.read_bytes(), args.pitch)
    except (OSError, ValueError) as error:
        parser.exit(1, f"{error}\n")
    print(f"{args.case} matched all {WIDTH * HEIGHT} RGBA pixels")
