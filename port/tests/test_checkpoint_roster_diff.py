import struct
import unittest
from tag_checkpoint_roster_diff import compare,packet

def fixture():
    tags=((b"TCFC0001",648),(b"TCAC0004",256),(b"TCFL0001",519),(b"TCBODY02",1920),(b"TCGRND01",96),(b"TCVOL001",32),(b"TCCUT001",188),(b"TCBLNK01",48),(b"TCLOOK01",136),(b"TCANI001",32),(b"TCPOSE01",32))
    actor=bytearray(32)
    for magic,n in tags:
        section=bytearray(n);section[:8]=magic
        if magic!=b"TCFC0001":struct.pack_into("<I",section,8,n)
        actor+=section
    struct.pack_into("<I",actor,24,len(actor))
    p=bytearray(32)+actor;p[:8]=b"TCROST08"
    struct.pack_into("<6I",p,8,len(p),1,len(p),0,8,0)
    return p

class DifferenceTests(unittest.TestCase):
    def test_equal(self):
        p=fixture();self.assertTrue(compare(p,p)["packets_match"])
    def test_scratch_attribution(self):
        a=fixture();b=bytearray(a);struct.pack_into("<I",b,32+32+648+128,1)
        row=compare(a,b)["actors"][0]["changes"][0]
        self.assertEqual(row["description"],dict(field="action scratch",lane=2,native_offset="0x3d8"))
        self.assertEqual((row["source_word"],row["receiver_word"]),(0,1))
    def test_camera_attribution(self):
        a=fixture();b=bytearray(a);struct.pack_into("<f",b,32+32+488,1.0)
        self.assertEqual(compare(a,b)["actors"][0]["changes"][0]["description"]["native_offset"],"0x4a0")
    def test_reject_bad_headers_and_truncation(self):
        p=fixture()
        for n in (0,31,63,len(p)-1):
            with self.assertRaises(ValueError):packet(p[:n])
        p[64:72]=b"UNKNOWN!"
        with self.assertRaises(ValueError):packet(p)
    def test_audit_differences_not_restore_pass(self):
        p=fixture();a="checkpoint history audit: role=export tick=30 phase=1 actor=0 target=0 memberA0=1 flag3=1 flagB1=0"
        b=a.replace("memberA0=1","memberA0=0").replace("export","import")
        r=compare(p,p,a,b)
        self.assertTrue(r["analysis_only_not_a_passing_restore"])
        self.assertEqual(r["runtime_audit_differences"][0]["receiver"]["memberA0"],0)
        with self.assertRaises(ValueError):compare(p,p,a,"")
if __name__=="__main__":unittest.main()
