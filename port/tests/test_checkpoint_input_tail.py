import struct,unittest
from tag_checkpoint_archive import checksum
from tag_checkpoint_input_tail import inspect

def fixture():
    snapshot=bytearray(280);snapshot[:8]=b'TCBND001';struct.pack_into('<IIQ',snapshot,8,len(snapshot),9,1)
    p=bytearray(96+2*180);p[:8]=b'TCLTAIL1';struct.pack_into('<IIQQQQQIIQQ',p,8,len(p),2,1,2,3,400,checksum(snapshot),3,180,401,403)
    refresh(p);return p,snapshot

def refresh(p):struct.pack_into('<Q',p,80,checksum(p[:80]+p[88:]))
class TailTests(unittest.TestCase):
    def test_valid_context_and_snapshot_binding(self):
        p,s=fixture();self.assertEqual(inspect(p,s)['boundary'],400)
        with self.assertRaises(ValueError):inspect(p,b'TCBND001')
        changed=bytearray(s);changed[-1]^=1
        with self.assertRaises(ValueError):inspect(p,changed)
    def test_bad_metadata_even_with_recomputed_checksum(self):
        for offset,value,fmt in [(12,601,'I'),(32,0,'Q'),(56,0,'I'),(56,1024,'I'),(64,402,'Q'),(72,404,'Q'),(88,1,'Q')]:
            p,s=fixture();struct.pack_into('<'+fmt,p,offset,value);refresh(p)
            with self.assertRaises(ValueError):inspect(p,s)
    def test_truncation_and_changed_payload(self):
        p,s=fixture()
        with self.assertRaises(ValueError):inspect(p[:-1],s)
        p[-1]^=1
        with self.assertRaises(ValueError):inspect(p,s)
if __name__=='__main__':unittest.main()
