"""Offline ownership investigation for trusted local Windows x64 captures.

Reports allocations containing differing bytes. It never loads captured memory
into the game, and does not decide which allocations are safe to omit.
"""
import argparse
import json
import struct
from tag_checkpoint_audit import read


def allocation_layout(regions):
    extras = [(address, data) for kind, address, data in regions if kind == 'port-extra']
    if len(extras) != 4 or len(extras[0][1]) != 8 or len(extras[2][1]) != 4:
        raise ValueError('Expected Windows x64 allocator diagnostic layout')
    base, arena = extras[3]
    end, = struct.unpack('<Q', extras[0][1])
    count, = struct.unpack('<i', extras[2][1])
    if end != base + len(arena) or not 0 <= count <= len(extras[1][1]) // 16:
        raise ValueError('Invalid allocator bounds')
    free = {}
    for index in range(count):
        size, head = struct.unpack_from('<QQ', extras[1][1], index * 16)
        if size < 256 or size % 256:
            raise ValueError('Invalid free-list allocation size')
        while head:
            offset = head - base
            if offset in free or offset < 0 or offset % 256 or offset + size > len(arena):
                raise ValueError('Invalid or cyclic allocator free list')
            free[offset] = size
            head, = struct.unpack_from('<Q', arena, offset)
    layout = []
    offset = 0
    while offset < len(arena):
        if len(arena) - offset < 8:
            raise ValueError('Truncated allocation header')
        size = free.get(offset) or struct.unpack_from('<Q', arena, offset)[0]
        if size < 256 or size % 256 or offset + size > len(arena):
            raise ValueError('Invalid allocation extent')
        layout.append((offset, size, offset in free))
        offset += size
    if not set(free).issubset({entry[0] for entry in layout}):
        raise ValueError('Free list overlaps an allocation')
    return base, arena, layout


def compare(left, right):
    a, b = read(left), read(right)
    if a[0] != b[0]:
        raise ValueError('Captures must describe the same frame')
    base, arena, layout = allocation_layout(a[2])
    other_base, other, other_layout = allocation_layout(b[2])
    if base != other_base or layout != other_layout:
        raise ValueError('Allocator layouts differ; address matching is not portable')
    changes = []
    for offset, size, free in layout:
        x, y = arena[offset:offset+size], other[offset:offset+size]
        if x == y:
            continue
        changes.append(dict(offset=offset, address=hex(base+offset+64),
                            allocation_bytes=size, free=free,
                            changed_bytes=sum(i != j for i, j in zip(x, y))))
    return dict(frame=a[0], semantic_match=a[1] == b[1], differing_allocations=changes)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('left')
    parser.add_argument('right')
    parser.add_argument('--output')
    args = parser.parse_args()
    result = json.dumps(compare(args.left, args.right), indent=2)
    if args.output:
        from pathlib import Path
        Path(args.output).write_text(result + '\n')
    print(result)
