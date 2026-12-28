import struct,unittest
from tag_checkpoint_snapshot import encode,parts
from tag_checkpoint_archive import checksum

def archive(values,magic):
    at=64+24*len(values);out=bytearray(at+sum(map(len,values)));out[:8]=magic
    struct.pack_into('<IIQIII',out,8,len(out),len(values),123,2,4,30)
    for i,value in enumerate(values):
        struct.pack_into('<IIIIQ',out,64+24*i,i+1,len(value),at,0,checksum(value));out[at:at+len(value)]=value;at+=len(value)
    return bytes(out)
def fixture(future=1):
    first=b'A'*32;later=bytes([future])*32
    disc=bytearray(32+9*32);struct.pack_into('<I',disc,24,32);disc[32:64]=first;disc[64:]=later*8
    values=[bytes(disc)]
    for _ in range(3):
        section=bytearray(24+9*32);struct.pack_into('<I',section,8,32);section[24:56]=first;section[56:]=later*8;values.append(bytes(section))
    roster=bytearray(112+10*32+2528);struct.pack_into('<II',roster,32,112,32);roster[112:144]=first;roster[144:432]=later*9;roster[-2528:]=bytes([future])*2528;values.append(bytes(roster))
    return archive([archive(values,b'TCCOMB01')]+[b'K'*32,b'B'*32,b'G'*32,b'C'*32],b'TCBTTL02')
class SnapshotTests(unittest.TestCase):
    def test_one_boundary_no_future_samples_or_late_rng(self):
        a=encode(fixture(1));b=encode(fixture(2));self.assertEqual(a,b)
        values=parts(a,b'TCBND001',9);self.assertEqual(values[:5],[b'A'*32]*5);self.assertEqual(len(a),568)
    def test_context_checksum_truncation_and_duplicate_sections_reject(self):
        original=fixture()
        for data in (original[:-1],original+b'x'):
            with self.assertRaises(ValueError):encode(data)
        changed=bytearray(original);changed[-1]^=1
        with self.assertRaises(ValueError):encode(changed)
        changed=bytearray(original);struct.pack_into('<I',changed,64+24,1)
        with self.assertRaises(ValueError):encode(changed)
        changed=bytearray(original);struct.pack_into('<Q',changed,16,124)
        with self.assertRaises(ValueError):encode(changed)
if __name__=='__main__':unittest.main()
