import unittest
from readback import BACKGROUND, FOREGROUND, HEIGHT, WIDTH, PITCH, check, reference


class ReadbackTests(unittest.TestCase):
    def test_coverage(self):
        check("clear", BACKGROUND * (WIDTH * HEIGHT))
        data = reference("triangle")
        self.assertEqual(data.count(FOREGROUND), 768)
        self.assertEqual(data[8*PITCH+32:8*PITCH+36], FOREGROUND)
        self.assertEqual(data[8*PITCH+220:8*PITCH+224], BACKGROUND)

    def test_padded_rows(self):
        data = reference("triangle")
        rows = [data[i:i+PITCH] for i in range(0, len(data), PITCH)]
        check("triangle", b"".join(row + b"\xcc"*16 for row in rows), PITCH + 16)
        with self.assertRaises(ValueError):
            check("triangle", b"".join(reversed(rows)))

    def test_damage(self):
        data = bytearray(reference("triangle"))
        data[3] = 0
        data[-1] = 0
        with self.assertRaisesRegex(ValueError, r"2 pixels differ, first at \(0,0\)"):
            check("triangle", data)
        with self.assertRaisesRegex(ValueError, "768 pixels"):
            check("triangle", reference("clear"))
        with self.assertRaises(ValueError):
            check("clear", bytes.fromhex("533219ff") * WIDTH * HEIGHT)

    def test_size(self):
        data = reference("clear")
        for size in (PITCH-4, PITCH+1):
            with self.assertRaisesRegex(ValueError, "pitch"):
                check("clear", data, size)
        for bad in (data[:-1], data + b"\x00"):
            with self.assertRaisesRegex(ValueError, "bytes"):
                check("clear", bad)


if __name__ == "__main__":
    unittest.main()
