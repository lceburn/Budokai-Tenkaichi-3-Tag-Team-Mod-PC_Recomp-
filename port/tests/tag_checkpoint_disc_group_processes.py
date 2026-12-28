"""Trusted-file, fresh-process four-shot/queue integration fixture.

Both phases use a fixed arena and neutral fighters. This does not restore a
full battle, transfer anything through a room, or admit a new player.
"""
import argparse
import pathlib
import re
import struct
import subprocess
import sys

p = argparse.ArgumentParser()
p.add_argument("--exe", type=pathlib.Path, default=pathlib.Path("port/build/bt3.exe"))
p.add_argument("--data", type=pathlib.Path, required=True)
p.add_argument("--label", default="checkpoint-disc-group")
p.add_argument("--base-port", type=int, default=17535)
p.add_argument("--lag", action="store_true")
p.add_argument("--pool", action="store_true", help="Also restore flat pool topology/RNG, then verify next allocation and draws")
a = p.parse_args()
assert re.fullmatch(r"[A-Za-z0-9_-]+", a.label)
assert 1 <= a.base_port <= 65533
root = pathlib.Path(__file__).resolve().parents[2]
out = root / "port/build/tag-online" / a.label
out.mkdir(parents=True, exist_ok=True)
paths = {role: out / (role + ".trace") for role in ("host", "guest")}
base = [sys.executable, str(root / "port/tests/tag_online_runtime.py"), "--bt4",
        "--exe", str(a.exe.resolve()), "--data", str(a.data.resolve()),
        "--players", "2", "--size", "2,2", "--case", "102", "--frames", "1800",
        "--timeout", "120", "--input", "--input-spread",
        "--env", "BT3_WARRIOR_MODELS=0", "--env", "BT3_CHECKPOINT_DISC_GROUP_TEST=1",
        "--env", "BT3_CHECKPOINT_DISC_QUEUE_TEST=1", "--env", "BT3_CHECKPOINT_FIGHTER_TEST=1200"]
if a.lag:
    base.append("--lag")
if a.pool:
    base += ["--env", "BT3_CHECKPOINT_DISC_POOL_TEST=1"]

def run(phase, port):
    cmd = base + ["--port", str(port), "--label", a.label + "-" + phase]
    for role in paths:
        setting = ("BT3_CHECKPOINT_DISC_GROUP_OUT=" + str(paths[role]) if phase == "export"
                   else "BT3_CHECKPOINT_DISC_GROUP_IN=" + str(paths["host"]))
        cmd += ["--client-env", role + ":" + setting]
        for marker in ("checkpoint disc group: " + phase.upper() + " PASS; shots=4 snapshots=10",
                       "checkpoint disc group release: PASS", "checkpoint disc group expiry: PASS"):
            cmd += ["--expect", role + ":" + marker]
        if a.pool:
            cmd += ["--expect", role + ":checkpoint disc pool: " + phase.upper() + " PASS; active/free order, next allocation and 16 draws from each RNG match"]
    subprocess.run(cmd, cwd=root, check=True)
    if a.lag:
        for role in paths:
            path = root / "port/build/tag-online" / (a.label + "-" + phase) / ("bt4-" + role + ".log")
            counts = [int(x) for x in re.findall(r"rollbacks (\d+)", path.read_text(errors="replace"))]
            assert max(counts, default=0) > 0, (path, "No actual rollback exercised")

run("export", a.base_port)
blobs = [path.read_bytes() for path in paths.values()]
for blob in blobs:
    assert blob[:8] == b"TCGT0001" and len(blob) == 32 + 10 * 3344
    assert struct.unpack_from("<II", blob, 8) == (len(blob), 10)
    assert struct.unpack_from("<II", blob, 24) == (4, 3344)
assert blobs[0] == blobs[1], "Source paired traces differ"
print("PASS source paired four-shot/queue traces byte-identical", flush=True)
if a.pool:
    extra = [path.with_name(path.name + ".pool").read_bytes() for path in paths.values()]
    for blob in extra:
        assert blob[:8] == b"TCPR0001" and len(blob) == 31892
        assert struct.unpack_from("<II", blob, 8) == (len(blob), 10)
        assert struct.unpack_from("<II", blob, 24) == (3160, 30)
        assert blob[16:24] == blobs[0][16:24], "Companion build identity differs"
    assert extra[0] == extra[1], "Source paired pool/RNG traces differ"
    print("PASS source paired pool/RNG companion traces byte-identical", flush=True)
# All exporters have exited. Both fresh receivers import the earlier host's
# file and construct tasks in reverse logical order before binding the queue.
run("import", a.base_port + 2)
print("PASS fresh-process four-shot and held-queue restore, native release order, eight battle frames and natural expiry; fixed fixture, not full battle restoration")
