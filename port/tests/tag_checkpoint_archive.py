"""Canonical experimental archive used by the local combined-checkpoint harness.

The C runtime independently validates every nested record before exposing it.
This packages completed source-process traces; it is not live join transport.
"""
import struct
from pathlib import Path


def checksum(data):
    value = 14695981039346656037
    for byte in data:
        value = ((value ^ byte) * 1099511628211) & ((1 << 64) - 1)
    return value


def encode(base):
    parts = [Path(str(base) + ext).read_bytes()
             for ext in ("", ".aura", ".rigid", ".objects", ".roster")]
    build, = struct.unpack_from("<Q", parts[0], 16)
    assert all(struct.unpack_from("<Q", part, 16)[0] == build for part in parts)
    stage, = struct.unpack_from("<I", parts[3], 24 + 12)
    first, = struct.unpack_from("<I", parts[4], 32)
    actors, = struct.unpack_from("<I", parts[4], first + 12)
    total = 184 + sum(map(len, parts))
    assert total <= 48 * 1024 * 1024
    output = bytearray(total)
    output[:8] = b"TCCOMB01"
    struct.pack_into("<IIQIIIII", output, 8, total, 5, build, stage, actors, 30, 31, 1)
    at = 184
    for index, part in enumerate(parts):
        struct.pack_into("<IIIIQ", output, 64 + index * 24,
                         index + 1, len(part), at, 0, checksum(part))
        output[at:at + len(part)] = part
        at += len(part)
    return bytes(output)
