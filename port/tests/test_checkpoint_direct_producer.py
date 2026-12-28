import unittest
from tag_checkpoint_direct_producer import validate_publications, projectile_evidence, match_relay_actions
class RelayActions(unittest.TestCase):
 def test_separate_actions(self):
  bind='whole fresh bind: PASS source_tick=31 source_frame=100 local_frame=50\n'
  host='seat relay: HOST ACTION frame=130\nseat relay: KI ACTION frame=135\n'
  watch=bind+'seat relay: HOST ACTION frame=80\nseat relay: KI ACTION frame=85\n'
  self.assertEqual(match_relay_actions(host,watch,120,150,'HOST'),1)
  with self.assertRaises(AssertionError):match_relay_actions(host,watch,120,150,'HOST',guest='')
  with self.assertRaises(AssertionError):match_relay_actions(host,watch.replace('HOST','KI'),120,150,'HOST')
 def test_rebased_frames(self):
  bind='whole fresh bind: PASS source_tick=31 source_frame=100 local_frame=50\n'
  host='seat relay: KI ACTION frame=130\n'*2
  watch=bind+'seat relay: KI ACTION frame=80\n'
  self.assertEqual(match_relay_actions(host,watch,120,150),1)
  for invalid in (bind,watch.replace('frame=80','frame=81'),watch+bind.replace('=100','=102')):
   with self.assertRaises(AssertionError):match_relay_actions(host,invalid,120,150)

class CombatProof(unittest.TestCase):
 def groups(self,*counts):
  return {t:[{'type':0,'values':[4]+[0]*7+[n]}]+[{'type':5,'values':[0,1,i,90]} for i in range(n)] for t,n in enumerate(counts,31)}
 def test_late_entry_excludes_old_shots(self):
  with self.assertRaises(AssertionError):projectile_evidence(self.groups(1,0),32)
 def test_expired_only(self):
  groups=self.groups(1)
  groups[31][1]['values'][3]=0
  with self.assertRaises(AssertionError):projectile_evidence(groups,31)
 def test_pool_overflow(self):
  with self.assertRaises(AssertionError):projectile_evidence(self.groups(151),31)
 def test_active_samples(self):
  self.assertEqual(projectile_evidence(self.groups(0,2,0,1),31),dict(first=32,last=34,samples=2,peak=2))

class DirectPublicationClock(unittest.TestCase):
 def setUp(self):self.rows=[(1,1060,31),(2,1572,287),(3,2084,543)]
 def test_first_real_generation_is_one(self):validate_publications(self.rows,1000)
 def test_missing_first_generation_rejected(self):
  with self.assertRaises(AssertionError):validate_publications(self.rows[1:],1000)
 def test_fake_initial_clock_rejected(self):
  with self.assertRaises(AssertionError):validate_publications(self.rows,999)
 def test_duplicate_generation_rejected(self):
  with self.assertRaises(AssertionError):validate_publications(self.rows+[self.rows[-1]],1000)
 def test_regressed_frame_rejected(self):
  with self.assertRaises(AssertionError):validate_publications(self.rows+[(4,1060,31)],1000)
 def test_initial_origin_cannot_be_archive_tick(self):
  with self.assertRaises(AssertionError):validate_publications(self.rows,1000,30)
 def test_boolean_clock_rejected(self):
  with self.assertRaises(AssertionError):validate_publications([(True,1060,31)],1000)
 def test_overflow_clock_rejected(self):
  with self.assertRaises(AssertionError):validate_publications([(1,2**32,31)],1000)
 def test_negative_boundary_rejected(self):
  with self.assertRaises(AssertionError):validate_publications([(1,-1,31)],1000)
 def test_empty_rejected(self):
  with self.assertRaises(AssertionError):validate_publications([],1000)
if __name__=='__main__':unittest.main()
