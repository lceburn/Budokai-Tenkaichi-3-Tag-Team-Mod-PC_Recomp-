"""Structural checks for the private allocator diagnostic, not wire validation."""
import struct
import unittest
from tag_checkpoint_arena import allocation_layout


def regions(arena, free=b'', count=0):
    base = 0x13000000
    return [('port-extra', 0, struct.pack('<Q', base+len(arena))),
            ('port-extra', 0, free), ('port-extra', 0, struct.pack('<i', count)),
            ('port-extra', base, arena)]


class LayoutTest(unittest.TestCase):
    def test_active_and_freed_blocks(self):
        data = bytearray(512)
        struct.pack_into('<Q', data, 0, 256)
        # The freed header holds its next pointer, not its original size.
        _, _, layout = allocation_layout(regions(data, struct.pack('<QQ', 256, 0x13000100), 1))
        self.assertEqual(layout, [(0, 256, False), (256, 256, True)])

    def test_extent_overflow(self):
        data = struct.pack('<Q', 512)+bytes(248)
        with self.assertRaises(ValueError):
            allocation_layout(regions(data))

    def test_free_cycle(self):
        data = bytearray(256)
        struct.pack_into('<Q', data, 0, 0x13000000)
        with self.assertRaisesRegex(ValueError, 'cyclic'):
            allocation_layout(regions(data, struct.pack('<QQ', 256, 0x13000000), 1))

    def test_overlapping_free_block(self):
        data = bytearray(512)
        struct.pack_into('<Q', data, 0, 512)
        with self.assertRaisesRegex(ValueError, 'overlaps'):
            allocation_layout(regions(data, struct.pack('<QQ', 256, 0x13000100), 1))

    def test_negative_count(self):
        with self.assertRaises(ValueError):
            allocation_layout(regions(bytes(256), count=-1))

    def test_wrong_arena_end(self):
        data = regions(bytes(256))
        data[0] = ('port-extra', 0, struct.pack('<Q', 1))
        with self.assertRaises(ValueError):
            allocation_layout(data)


if __name__ == '__main__':
    unittest.main()
