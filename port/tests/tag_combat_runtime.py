"""Native charge-cancel and transformation-burst fixtures with private game data.

Burst requires a saved custom warrior whose first form powers up and whose
target's first form returns to base. Use a disposable copy of the saved library.
Socket equivalents are tag_online_runtime.py --case 14 (guard) / 15 (burst).
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[2]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("kind", choices=("guard", "burst"))
    parser.add_argument("--data", type=Path, required=True)
    parser.add_argument("--exe", type=Path, default=ROOT / "port/build/bt3.exe")
    parser.add_argument("--character", type=int, default=250)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--gpu", action="store_true")
    parser.add_argument("--burst-off", action="store_true")
    parser.add_argument("--shared-transform", action="store_true")
    parser.add_argument("--shot-vblank", type=int, default=1540)
    args = parser.parse_args()
    out = args.output.resolve()
    out.mkdir(parents=True, exist_ok=True)
    settings = out / "settings.txt"
    settings.write_text("tag_extra_intros=0\ntag_transform_burst="+
                        str(int(not args.burst_off))+"\n"+
                        "tag_keep_nonult_camera="+str(int(not args.shared_transform))+
                        "\ntag_shared_transform=1\ntag_melee_contact=0\n")
    env = {k: v for k, v in os.environ.items() if not k.startswith("BT3_")}
    env.update(BT3_DATA=str(args.data.resolve()), BT3_SETTINGS=str(settings),
               BT3_SAVES=str(out / "saves"), BT3_GS="gpu" if args.gpu else "none",
               BT3_DEMO="1", BT3_UNCAPPED="1", BT3_TAG_TEAM="1", BT3_TAG_PLAY="4",
               BT3_TAG_ROSTER="2,2", BT3_TEST_FRAMES="1800", BT3_TAG_TRACE="1",
               BT3_TAG_TEST_CINEMA="29" if args.kind == "guard" else "30",
               BT3_TAG_SPECIAL_CHARACTER=str(args.character), BT3_WARRIOR_MODELS="1",
               BT3_WARRIOR_NATIVE_HEAD_TEST="1", BT3_WARRIOR_NATIVE_HAND_TEST="1",
               BT3_WARRIOR_NATIVE_BODY_TEST="1", BT3_UPDATE_CHECK="0",
               SDL_AUDIO_DRIVER="dummy")
    if args.gpu:
        env.update(BT3_SHOT_VBLANK=str(args.shot_vblank), BT3_SHOT_DIR=str(out))
    log = out / "game.log"
    with log.open("w") as stream:
        result = subprocess.run([str(args.exe.resolve())], cwd=ROOT, env=env,
                                stdout=stream, stderr=subprocess.STDOUT, timeout=140)
    text = log.read_text(errors="replace")
    passed = result.returncode == 0 and "PASS check=99" in text and "fixture: FAIL" not in text
    if args.kind == "guard":
        passed = passed and all(f"PASS check={n}" in text for n in range(2900, 3000))
        passed = passed and all(f"PASS check={n}" in text for n in range(3070, 3075))
        passed = passed and all(f"PASS check={n}" in text for n in range(3200, 3206))
        passed = passed and all(f"PASS check={n}" in text for n in range(3210, 3216))
        passed = passed and all(f"PASS check={n}" in text for n in range(3250, 3256))
    else:
        passed = passed and all(f"PASS check={n}" in text for n in (3102, 3105, 3106, 3108))
        passed = passed and all(f"PASS check={n}" in text for n in (3114, 3115))
        if not args.burst_off:
            passed = passed and all(f"PASS check={n}" in text for n in (3111, 3112, 3113))
    (out / "result.json").write_text(json.dumps(dict(kind=args.kind, passed=passed,
                                                   exit=result.returncode,
                                                   executable_sha256=hashlib.sha256(args.exe.read_bytes()).hexdigest()), indent=2) + "\n")
    print(("PASS " if passed else "FAIL ") + args.kind, flush=True)
    raise SystemExit(0 if passed else 1)


if __name__ == "__main__":
    main()
