"""Bounded comparison of read-only effect inventories, never restore input."""
import json
from pathlib import Path
from tag_checkpoint_continuation import schedule


def read_audit(path, end, start=121, from_tick=None, windows=None):
    allowed = {30, 31, 32} | schedule(end,start)
    required = allowed.copy()
    if windows is not None:
        from tag_checkpoint_observation_windows import select
        if from_tick is not None:raise ValueError("Ambiguous effect selection")
        required=select(required,windows,end)
    if from_tick is not None:
        if type(from_tick) is not int or not min(required)<=from_tick<=end:raise ValueError("Invalid later effect start")
        required={t for t in required if t>=from_tick}
    path = Path(path)
    if path.stat().st_size > 64 * 1024 * 1024:
        raise ValueError("Effect audit exceeds bound")
    groups = {}
    current = []

    def finish():
        if not current:
            return
        first = current[0]
        counts = [sum(r["type"] == kind for r in current) for kind in (1, 3, 4)]
        if counts != first["values"][1:4]:
            raise ValueError("Incomplete effect inventory")
        shots=[r["values"] for r in current if r["type"]==5]
        seen=set()
        for shot in shots:
            actor,pool,slot=shot[:3]
            key=(actor,pool,slot)
            if actor>=first["values"][0] or pool not in (1,2) or slot>=(20 if pool==1 else 10) or key in seen:
                raise ValueError("Invalid ki blast binding")
            seen.add(key)
        if len(shots)!=first["values"][8]:
            raise ValueError("Incomplete ki blast inventory")
        if first["phase"] == 1 and first["tick"] in required:
            groups[first["tick"]] = current.copy()

    with path.open(encoding="utf-8") as source:
        for line in source:
            if len(line) > 2048:
                raise ValueError("Oversized effect record")
            r = json.loads(line)
            if not isinstance(r, dict) or set(r) != {"schema", "type", "tick", "phase", "values"}:
                raise ValueError("Invalid effect record")
            if any(type(r[k]) is not int for k in ("schema", "type", "tick", "phase")):
                raise ValueError("Invalid effect header")
            if r["schema"] != 1 or r["type"] not in range(6) or r["phase"] not in (0, 1):
                raise ValueError("Unknown effect record")
            if (r["tick"] not in allowed and not (r["phase"]==0 and r["tick"]==30)) or (r["phase"] == 0 and r["tick"] != 30):
                raise ValueError("Unexpected effect sample")
            if not isinstance(r["values"], list) or len(r["values"]) != 13 or any(type(v) is not int or not 0 <= v <= 0xffffffff for v in r["values"]):
                raise ValueError("Invalid effect values")
            if r["type"] == 0:
                finish()
                current.clear()
                if not 1 <= r["values"][0] <= 15 or r["values"][6] != 1:
                    raise ValueError("Invalid effect summary")
            elif not current or (r["tick"], r["phase"]) != (current[0]["tick"], current[0]["phase"]):
                raise ValueError("Mixed effect observation")
            current.append(r)
            if len(current) > 1024:
                raise ValueError("Effect inventory exceeds bound")
    finish()
    if set(groups) != required:
        raise ValueError("Missing effect samples")
    return groups


def compare_audits(source, receiver, end, output=None, start=121, from_tick=None):
    return compare_observations(read_audit(source,end,start),read_audit(receiver,end,start,from_tick),end,output,from_tick)

def compare_observations(left,right,end,output=None,from_tick=None):
    """Compare already fully validated read_audit results; no file cache."""
    if from_tick is not None:left={t:g for t,g in left.items() if t>=from_tick}
    report = dict(match=True, through=end, samples=len(left), scope="Exact read-only supported effect inventories; not arbitrary battle or live join proof")
    for tick in sorted(left):
        if left[tick] != right[tick]:
            report.update(match=False, tick=tick, source_records=len(left[tick]), receiver_records=len(right[tick]))
            index = next((i for i, (a, b) in enumerate(zip(left[tick], right[tick])) if a != b), min(len(left[tick]), len(right[tick])))
            report["record"] = index
            if index < min(len(left[tick]), len(right[tick])):
                a, b = left[tick][index], right[tick][index]
                report.update(source_type=a["type"], receiver_type=b["type"])
                report["value"] = next((i for i, (x, y) in enumerate(zip(a["values"], b["values"])) if x != y), None)
            break
    if output:
        Path(output).write_text(json.dumps(report, indent=2) + "\n")
    return report
