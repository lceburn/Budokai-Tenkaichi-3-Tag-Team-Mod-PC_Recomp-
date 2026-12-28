import unittest
from tag_checkpoint_natural_producer_verify import witness

class NativeProducerWitness(unittest.TestCase):
 def text(self,actors=4,different=4,placements=0,actions=0):
  return f"checkpoint natural producer: SPAWN actors={actors} differs_from_fixture={different} placement_calls={placements} action_requests={actions}; native starting poses retained\ncheckpoint history: battleTick=618"
 def test_accepts_actual_native_pose_witness(self):
  self.assertEqual(witness(self.text(),4)['nonfixture_poses'],4)
 def test_ten_fighters(self):
  self.assertEqual(witness(self.text(10,10),10)['actors'],10)
 def test_identical_rollback_witnesses_accepted(self):
  self.assertEqual(witness(self.text()+self.text(),4)['nonfixture_poses'],4)
 def test_missing_or_conflicting_witness_rejected(self):
  for text in ('',self.text()+self.text(different=3)):
   with self.assertRaises(AssertionError):witness(text,4)
 def test_prepared_or_wrong_roster_rejected(self):
  for text in (self.text(different=0),self.text(different=5),self.text(actors=3),self.text(placements=1),self.text(actions=1)):
   with self.assertRaises(AssertionError):witness(text,4)
 def test_late_witness_rejected(self):
  with self.assertRaises(AssertionError):witness('checkpoint history:'+self.text(),4)
 def test_failed_roundtrip_rejected(self):
  with self.assertRaises(AssertionError):witness(self.text()+'checkpoint whole native roundtrip: FAIL',4)

if __name__=='__main__':unittest.main()
