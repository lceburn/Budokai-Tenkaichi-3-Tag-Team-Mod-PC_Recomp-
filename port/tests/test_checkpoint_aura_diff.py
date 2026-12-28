import struct,unittest
from tag_checkpoint_aura_diff import describe
class AuraMismatchDetails(unittest.TestCase):
 def packet(self,n):
  a=64+n*(1240+50*196+18*164);g=32+86*n+64+n*(672+70*180);p=bytearray(32+a+g);p[:8]=b'TCAV0001';struct.pack_into('<IIII',p,8,len(p),n,a,g);return p,32+a+32+68*n
 def test_captured_ten_fighter_mismatch(self):
  a,at=self.packet(10);b=a.copy();a[at+2*18+7]=4;a[at+2*18+16]=4;d=describe(a,b)
  self.assertEqual(d['actor'],2);self.assertEqual(d['native_offset'],'0x1269');self.assertEqual(d['different_effect_bits'],[58]);self.assertEqual(d['total_differing_bytes'],2)
 def test_previous_request(self):
  a,at=self.packet(4);b=a.copy();b[at+3*18+9]=128;d=describe(a,b);self.assertEqual((d['actor'],d['history'],d['different_effect_bits']),(3,'previous',[7]))
 def test_unchanged(self):
  a,_=self.packet(10);self.assertIsNone(describe(a,a))
 def test_other_field_preserved(self):
  a,_=self.packet(4);b=a.copy();b[50]=1;self.assertEqual(describe(a,b),dict(section='aura/glow',byte=50))
 def test_wrong_length(self):
  a,_=self.packet(4);self.assertIsNone(describe(a,a[:-1]))
 def test_wrong_actor_context(self):
  a,_=self.packet(4);b=a.copy();struct.pack_into('<I',b,12,10);self.assertIsNone(describe(a,b))
if __name__=='__main__':unittest.main()
