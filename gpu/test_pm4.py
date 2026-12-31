import struct
import unittest
from pm4 import packets

class PM4(unittest.TestCase):
    def test_mixed(self):
        stream = struct.pack('<5I', 0x40000101, 42, 0x70100001, 123, 0x70268000)
        self.assertEqual(list(packets(stream)), [(0,'REG 0x1',(42,)), (8,'CP_NOP',(123,)),
                                                 (16,'CP_WAIT_FOR_IDLE',())])

    def test_broken(self):
        for bad in (b'x', bytes(4), struct.pack('<I',0x70100001),
                    struct.pack('<I',0x70260000), struct.pack('<I',0x70a68000)):
            with self.assertRaises(ValueError):
                list(packets(bad))

if __name__ == '__main__':
    unittest.main()
