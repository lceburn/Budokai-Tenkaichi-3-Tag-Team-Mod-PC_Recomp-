import struct
import tempfile
import unittest
from pathlib import Path
from tag_checkpoint_continuation import MAGIC,read_stream,compare_streams,schedule

def group(tick,changed=False,build=123,glow=False,boundary=False):
    result=bytearray()
    for kind in range(1,8):
        data=bytearray(2528 if kind==7 else 16);data[:8]=MAGIC[kind]
        if kind!=7:struct.pack_into("<I",data,8,len(data))
        if glow and kind==5:
            a=64+4*(1240+50*196+18*164);g=32+86*4+64+4*(672+70*180)
            data=bytearray(32+a+g);data[:8]=b"TCAV0001";struct.pack_into("<IIII",data,8,len(data),4,a,g)
            data[32:40]=b"TCAU0001";struct.pack_into("<II",data,40,a,4)
            data[32+a:40+a]=b"TCGF0002";struct.pack_into("<II",data,40+a,g,4)
        if changed and kind==7:data[-1]=1
        result+=b"TCTAIL01"+struct.pack("<IIIIQII",40+len(data),kind,tick,4,build,2,int(boundary))+data
    return result
class ContinuationTests(unittest.TestCase):
    def test_reused_validated_source_checks_receivers_without_mutation(self):
        from tag_checkpoint_continuation import compare_observations
        import copy
        context=(123,2,4,1)
        left=(context,{35:{k:b"same" for k in range(1,8)},60:{k:b"same" for k in range(1,8)}})
        before=copy.deepcopy(left)
        right=(context,{60:{k:b"same" for k in range(1,8)}})
        self.assertTrue(compare_observations(left,right,900,from_tick=60)['match'])
        right[1][60][7]=b"different"
        self.assertEqual(compare_observations(left,right,900,from_tick=60)['group'],'rng')
        self.assertEqual(left,before)
        with self.assertRaises(ValueError):compare_observations(left,((456,2,4,1),right[1]),900,from_tick=60)
    def test_long_window_retains_complete_later_observations(self):
        ticks=sorted(schedule(1200,31))
        self.a.write_bytes(b''.join(group(t,boundary=True) for t in ticks))
        self.b.write_bytes(b''.join(group(t,boundary=True) for t in ticks if t>=510))
        self.assertEqual(compare_streams(self.a,self.b,1200,from_tick=510)['samples'],24)
        self.b.write_bytes(b''.join(group(t,boundary=True) for t in ticks if t>=510 and t!=1170))
        with self.assertRaises(ValueError):read_stream(self.b,1200,from_tick=510)
    def setUp(self):
        self.temp=tempfile.TemporaryDirectory();self.addCleanup(self.temp.cleanup);self.a=Path(self.temp.name)/"a";self.b=Path(self.temp.name)/"b"
    def test_glow_is_compared_and_nested_sizes_are_checked(self):
        original=group(121,glow=True);self.a.write_bytes(original);self.b.write_bytes(original)
        self.assertTrue(compare_streams(self.a,self.b,121)["match"])
        altered=bytearray(original);offset=altered.index(b"TCGF0002");altered[offset+32+68*4]^=1;self.b.write_bytes(altered)
        self.assertEqual(compare_streams(self.a,self.b,121)["group"],"aura/glow")
        struct.pack_into("<I",altered,offset+8,16);self.b.write_bytes(altered)
        with self.assertRaises(ValueError):read_stream(self.b,121)
    def test_boundary_catchup_starts_immediately_and_rejects_missing_ticks(self):
        self.assertEqual(len(schedule(120,31)),61);self.assertEqual(min(schedule(120,31)),31)
        self.assertEqual(len(schedule(900,31)),87)
        stream=b''.join(group(t,boundary=True) for t in sorted(schedule(120,31)))
        self.a.write_bytes(stream);self.b.write_bytes(stream)
        report=compare_streams(self.a,self.b,120);self.assertTrue(report['match']);self.assertTrue(report['boundary_only']);self.assertEqual(report['first_tick'],31)
        self.a.write_bytes(b''.join(group(t,boundary=True) for t in sorted(schedule(120,31)) if t!=32))
        with self.assertRaises(ValueError):read_stream(self.a,120)
        self.a.write_bytes(group(31,boundary=True)+group(32))
        with self.assertRaises(ValueError):read_stream(self.a,120)
    def test_cadence(self):
        self.assertEqual(len(schedule(900)),84);self.assertEqual(len(schedule(183)),61)
        with self.assertRaises(ValueError):schedule(1201)
        self.assertEqual(len(schedule(1200,31)),97)
    def test_extended_recovery_horizon_still_requires_complete_schedule(self):
        self.assertEqual(len(schedule(1800,31)),117)
        stream=b''.join(group(t,boundary=True) for t in sorted(schedule(1800,31)))
        self.a.write_bytes(stream);self.b.write_bytes(stream)
        self.assertTrue(compare_streams(self.a,self.b,1800)['match'])
        self.b.write_bytes(b''.join(group(t,boundary=True) for t in sorted(schedule(1800,31)) if t!=1230))
        with self.assertRaises(ValueError):read_stream(self.b,1800)
        with self.assertRaises(ValueError):schedule(1801,31)
    def test_streaming_fixture_cadence(self):
        self.assertEqual(len(schedule(2400,31)),137)
        self.assertEqual(len(schedule(3000,31)),157)
        self.assertEqual(len(schedule(3600,31)),177)
        with self.assertRaises(ValueError):schedule(3601,31)
        self.a.write_bytes(b''.join(group(t,boundary=True) for t in sorted(schedule(2400,31))))
        self.assertEqual(len(read_stream(self.a,2400)[1]),137)
        with self.assertRaises(ValueError):schedule(2401,31)
    def test_equal_and_exact_difference(self):
        self.a.write_bytes(group(121));self.b.write_bytes(group(121));self.assertTrue(compare_streams(self.a,self.b,121)["match"])
        self.b.write_bytes(group(121,True));r=compare_streams(self.a,self.b,121);self.assertFalse(r["match"]);self.assertEqual((r["tick"],r["group"],r["byte"]),(121,"rng",2527))
    def test_replay_uses_latest_complete_group(self):
        self.a.write_bytes(group(121,True)+group(121));self.b.write_bytes(group(121));self.assertTrue(compare_streams(self.a,self.b,121)["match"])
        self.a.write_bytes(group(121)+group(121,True));self.assertFalse(compare_streams(self.a,self.b,121)["match"])
    def test_incomplete_replay_not_hidden_by_prior_pass(self):
        self.a.write_bytes(group(121)+group(121)[:-1])
        with self.assertRaises(ValueError):read_stream(self.a,121)
    def test_missing_groups_and_reordered_sections(self):
        self.a.write_bytes(group(121))
        with self.assertRaises(ValueError):read_stream(self.a,122)
        data=group(121);struct.pack_into("<I",data,12,2);self.a.write_bytes(data)
        with self.assertRaises(ValueError):read_stream(self.a,121)
    def test_different_context_and_bad_type(self):
        self.a.write_bytes(group(121));self.b.write_bytes(group(121,build=124))
        with self.assertRaises(ValueError):compare_streams(self.a,self.b,121)
        data=group(121);data[40:48]=b"UNKNOWN!";self.a.write_bytes(data)
        with self.assertRaises(ValueError):read_stream(self.a,121)
    def test_later_boundary_requires_explicit_complete_suffix(self):
        ticks=sorted(schedule(120,31))
        self.a.write_bytes(b''.join(group(t,boundary=True) for t in ticks))
        self.b.write_bytes(b''.join(group(t,boundary=True) for t in ticks if t>=35))
        with self.assertRaises(ValueError):read_stream(self.b,120)
        result=compare_streams(self.a,self.b,120,from_tick=35)
        self.assertTrue(result['match']);self.assertEqual(result['first_tick'],35)
        self.b.write_bytes(b''.join(group(t,changed=t==36,boundary=True) for t in ticks if t>=35))
        self.assertEqual(compare_streams(self.a,self.b,120,from_tick=35)['tick'],36)
        self.b.write_bytes(b''.join(group(t,boundary=True) for t in ticks if t>=35 and t!=36))
        with self.assertRaises(ValueError):read_stream(self.b,120,from_tick=35)
        self.assertEqual(set(read_stream(self.b,120,from_tick=91)[1]),{120})
        with self.assertRaises(ValueError):read_stream(self.b,120,from_tick=121)
        self.b.write_bytes(b''.join(group(t,boundary=True) for t in ticks if t>=35 and t!=120))
        with self.assertRaises(ValueError):read_stream(self.b,120,from_tick=91)

if __name__=="__main__":unittest.main()
