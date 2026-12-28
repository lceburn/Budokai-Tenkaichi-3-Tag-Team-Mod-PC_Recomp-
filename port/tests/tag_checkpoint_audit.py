"""Compare private local captures at one agreed frame; never import memory."""
from pathlib import Path
import argparse
import hashlib
import json
import bisect
import re


def read(path):
    regions = []
    with Path(path).open('rb') as stream:
        header = stream.readline(256).decode('ascii').split()
        if len(header) != 5 or header[0] != 'TCJAUD1':
            raise ValueError('Invalid checkpoint audit header')
        frame, digest, count, extra = int(header[1]), header[2], int(header[3]), int(header[4])
        if not 0 < count <= 64 or not 0 <= extra <= 8:
            raise ValueError('Invalid checkpoint audit region count')
        total = 0
        for _ in range(count + extra):
            fields = stream.readline(256).decode('ascii').split()
            if len(fields) != 4 or fields[0] not in ('globals', 'heap', 'scratchpad', 'port-extra'):
                raise ValueError('Invalid checkpoint audit region')
            kind, address, size, _ = fields
            address, size = int(address, 16), int(size, 16)
            total += size
            if address < 0 or size < 0 or size > 256 * 1024 * 1024 or total > 512 * 1024 * 1024:
                raise ValueError('Checkpoint audit exceeds diagnostic limit')
            data = stream.read(size)
            if len(data) != size:
                raise ValueError('Incomplete checkpoint audit')
            regions.append((kind, address, data))
        if stream.read(1):
            raise ValueError('Unexpected checkpoint audit trailer')
    return frame, digest, regions


def compare(left, right, linker_map=None):
    a, b = read(left), read(right)
    if a[0] != b[0]:
        raise ValueError('Captures must describe the same simulation frame')
    if len(a[2]) != len(b[2]):
        raise ValueError('Captures have different state layouts')
    result = dict(frame=a[0], semantic_match=a[1] == b[1], captured_bytes=0,
                  identical_bytes=0, differing_regions=[])
    symbols = []
    if linker_map:
        for line in Path(linker_map).read_text(errors='replace').splitlines():
            match = re.fullmatch(r'\s+0x([0-9a-fA-F]+)\s+([A-Za-z_][A-Za-z_0-9.$]*)\s*', line)
            if match:
                symbols.append((int(match[1], 16), match[2]))
        symbols.sort()
    addresses = [entry[0] for entry in symbols]
    for index, (x, y) in enumerate(zip(a[2], b[2])):
        kind, address, data = x
        other_kind, other_address, other = y
        if kind != other_kind or len(data) != len(other):
            raise ValueError('Captures have different region layouts')
        result['captured_bytes'] += len(data)
        if data == other:
            result['identical_bytes'] += len(data)
            continue
        changes = 0
        spans = []
        start = None
        for offset, (old, new) in enumerate(zip(data, other)):
            if old != new:
                changes += 1
                if start is None:
                    start = offset
            elif start is not None:
                if len(spans) < 16:
                    spans.append((start, offset))
                start = None
        if start is not None and len(spans) < 16:
            spans.append((start, len(data)))
        result['identical_bytes'] += len(data) - changes
        details = []
        for start, end in spans:
            item = dict(offset=start, length=end-start, address=hex(address+start))
            position = bisect.bisect_right(addresses, address+start)-1
            if kind == 'globals' and position >= 0:
                base, name = symbols[position]
                item['preceding_symbol'] = name
                item['symbol_offset'] = address+start-base
            details.append(item)
        result['differing_regions'].append(dict(index=index, kind=kind, bytes=len(data),
                                                changed_bytes=changes, same_address=address == other_address,
                                                first_difference_spans=details))
    # Digests of local diagnostic files help reproduce an investigation, but
    # neither the files nor these hashes authorize loading received memory.
    result['audit_sha256'] = [hashlib.sha256(Path(p).read_bytes()).hexdigest() for p in (left, right)]
    return result


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('left', type=Path)
    parser.add_argument('right', type=Path)
    parser.add_argument('--output', type=Path)
    parser.add_argument('--map', type=Path, help='Same-build linker map; preceding symbols are diagnostic hints only')
    args = parser.parse_args()
    report = compare(args.left, args.right, args.map)
    text = json.dumps(report, indent=2)
    if args.output:
        args.output.write_text(text + '\n')
    print(text)
