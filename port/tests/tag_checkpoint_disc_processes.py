"""Two independent native room runs exchanging only a bounded disc trace.

This is a trusted local fixture, not live checkpoint transport/admission. The
second run starts fresh processes and imports the first host's numeric trace
against the same explicitly scripted fighter/arena context.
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
p.add_argument("--label", default="checkpoint-disc-processes")
p.add_argument("--base-port", type=int, default=17519)
p.add_argument("--lag", action="store_true")
p.add_argument("--battle-frames", action="store_true", help="Use case 101: normal battle passes between trace snapshots")
p.add_argument("--scripted-network-input", action="store_true",
               help="Vary network rows to exercise rollback; case 100 still injects neutral fighter controls")
a = p.parse_args()
assert re.fullmatch(r"[A-Za-z0-9_-]+", a.label)
assert 1 <= a.base_port <= 65533
root = pathlib.Path(__file__).resolve().parents[2]
out = root / "port/build/tag-online" / a.label
out.mkdir(parents=True, exist_ok=True)
host_trace, guest_trace = out / "source-host.trace", out / "source-guest.trace"
base = [sys.executable, str(root / "port/tests/tag_online_runtime.py"), "--bt4",
        "--exe", str(a.exe.resolve()), "--data", str(a.data.resolve()),
        "--players", "2", "--size", "2,2", "--case", "101" if a.battle_frames else "100", "--frames", "1800",
        "--timeout", "120", "--env", "BT3_WARRIOR_MODELS=0",
        "--env", "BT3_CHECKPOINT_DISC_FLIGHT_TEST=1",
        "--env", "BT3_CHECKPOINT_DISC_QUEUE_TEST=1",
        "--env", "BT3_CHECKPOINT_FIGHTER_TEST=1200"]
if a.lag:
    base.append("--lag")
if a.scripted_network_input:
    base += ["--input", "--input-spread"]
if a.battle_frames:
    base += ["--env", "BT3_CHECKPOINT_DISC_FRAME_TEST=1"]

def run(phase, port, settings, expected):
    cmd = base + ["--port", str(port), "--label", a.label + "-" + phase]
    for role, setting in settings:
        cmd += ["--client-env", role + ":" + setting]
    for role in ("host", "guest"):
        cmd += ["--expect", role + ":" + expected,
                "--expect", role + (":checkpoint disc frames: PASS; restored_age=4 continued_frames=8" if a.battle_frames else ":checkpoint disc flight: PASS; restored_age=4 continued_steps=8")]
        if a.battle_frames:
            cmd += ["--expect", role + ":checkpoint disc expiry: PASS; age=90 native task freed, owner queue unlinked and work cleared"]
    subprocess.run(cmd, cwd=root, check=True)
    if a.lag and a.scripted_network_input:
        for role in ("host", "guest"):
            log = root / "port/build/tag-online" / (a.label + "-" + phase) / ("bt4-" + role + ".log")
            counts = [int(n) for n in re.findall(r"rollbacks (\d+)", log.read_text(errors="replace"))]
            assert max(counts, default=0) > 0, (log, "No actual rollback was exercised")

run("export", a.base_port,
    [("host", "BT3_CHECKPOINT_DISC_TRACE_OUT=" + str(host_trace)),
     ("guest", "BT3_CHECKPOINT_DISC_TRACE_OUT=" + str(guest_trace))],
    "checkpoint disc trace: EXPORT PASS; snapshots=9")
raw = host_trace.read_bytes()
other = guest_trace.read_bytes()
for blob in (raw, other):
    assert len(blob) == 32 + 9 * 340 and blob[:8] == b"TCDT0001"
    assert struct.unpack_from("<II", blob, 8) == (len(blob), 9)
    assert struct.unpack_from("<II", blob, 24) == (0x239, int(a.battle_frames))
assert raw[16:24] == other[16:24], "Source processes used different build identities"
print("Source paired traces byte-identical:", raw == other, flush=True)
# These subprocesses launch fresh native clients after both export clients have
# exited. They both consume the earlier host process's file, not their own data.
run("import", a.base_port + 2,
    [("host", "BT3_CHECKPOINT_DISC_TRACE_IN=" + str(host_trace)),
     ("guest", "BT3_CHECKPOINT_DISC_TRACE_IN=" + str(host_trace))],
    "checkpoint disc trace: IMPORT PASS; snapshots=9")
print("PASS fresh-process ordinary projectile trace import: nine snapshots match with scripted surrounding context; not a full battle checkpoint or live join")
