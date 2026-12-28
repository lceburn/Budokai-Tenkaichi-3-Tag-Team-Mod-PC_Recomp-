import json
import tempfile
import unittest
from pathlib import Path
from tag_checkpoint_effect_audits import read_audit, compare_audits


def group(tick, changed=False):
    rows = [dict(schema=1, type=kind, tick=tick, phase=1, values=[0]*13) for kind in (0, 1, 3, 4)]
    rows[0]["values"] = [4, 1, 1, 1, 0, 0, 1, 1, 0, 0, 0, 0, 0]
    rows[1]["values"][0] = int(changed)
    return "".join(json.dumps(r) + "\n" for r in rows)


class EffectAuditTests(unittest.TestCase):
    def test_boundary_audit_covers_early_gap(self):
        import tempfile
        from tag_checkpoint_continuation import schedule
        with tempfile.TemporaryDirectory() as folder:
            path=Path(folder)/'audit';path.write_text(''.join(group(t) for t in sorted({30,31,32}|schedule(120,31))))
            self.assertEqual(len(read_audit(path,120,start=31)),62)
            path.write_text(''.join(group(t) for t in sorted({30,31,32}|schedule(120,31)) if t!=33))
            with self.assertRaises(ValueError):read_audit(path,120,start=31)
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.a = Path(self.temp.name)/"a"
        self.b = Path(self.temp.name)/"b"
        self.data = "".join(group(t) for t in (30, 31, 32, 121))
        self.a.write_text(self.data)
        self.b.write_text(self.data)

    def test_shot_inventory(self):
        def write(count, bindings):
            rows = [json.loads(line) for line in group(121).splitlines()]
            rows[0]["values"][8] = count
            for binding in bindings:
                rows.append(dict(rows[0], type=5, values=list(binding)+[0]*10))
            self.a.write_text(self.data + "".join(json.dumps(r)+"\n" for r in rows))
        write(2, [(0,1,19),(3,2,9)])
        self.assertEqual(len(read_audit(self.a,121)[121]),6)
        for count, bindings in [(1,[]),(1,[(4,1,0)]),(1,[(0,2,10)]),(1,[(0,0,0)]),(2,[(0,1,2)]*2)]:
            write(count,bindings)
            with self.assertRaises(ValueError):read_audit(self.a,121)

    def test_equal_and_difference(self):
        self.assertTrue(compare_audits(self.a, self.b, 121)["match"])
        self.b.write_text(self.data + group(121, True))
        result = compare_audits(self.a, self.b, 121)
        self.assertFalse(result["match"])
        self.assertEqual(result["tick"], 121)
        self.assertEqual((result["record"], result["source_type"], result["value"]), (1, 1, 0))

    def test_replay_latest_complete(self):
        self.a.write_text(self.data + group(121, True) + group(121))
        self.assertTrue(compare_audits(self.a, self.b, 121)["match"])

    def test_truncated_replay_rejected(self):
        self.a.write_text(self.data + group(121).splitlines()[0] + "\n")
        with self.assertRaises(ValueError): read_audit(self.a, 121)

    def test_missing_sample_rejected(self):
        self.a.write_text(self.data.replace(group(32), ""))
        with self.assertRaises(ValueError): read_audit(self.a, 121)

    def test_unknown_and_mixed_rejected(self):
        for data in (self.data.replace('"type": 1', '"type": 9', 1), self.data.replace('"tick": 30', '"tick": 31', 1)):
            self.a.write_text(data)
            with self.assertRaises(ValueError): read_audit(self.a, 121)


    def test_later_boundary_does_not_hide_missing_or_changed_effects(self):
        from tag_checkpoint_continuation import schedule
        ticks=sorted({30,31,32}|schedule(120,31))
        self.a.write_text(''.join(group(t) for t in ticks))
        self.b.write_text(''.join(group(t) for t in ticks if t>=35))
        with self.assertRaises(ValueError):read_audit(self.b,120,start=31)
        self.assertTrue(compare_audits(self.a,self.b,120,start=31,from_tick=35)['match'])
        self.b.write_text(''.join(group(t,changed=t==36) for t in ticks if t>=35))
        self.assertEqual(compare_audits(self.a,self.b,120,start=31,from_tick=35)['tick'],36)
        self.b.write_text(''.join(group(t) for t in ticks if t>=35 and t!=36))
        with self.assertRaises(ValueError):read_audit(self.b,120,start=31,from_tick=35)

if __name__ == "__main__": unittest.main()
