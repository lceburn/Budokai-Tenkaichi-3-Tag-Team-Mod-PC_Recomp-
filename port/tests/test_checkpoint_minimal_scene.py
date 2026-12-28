import unittest
from tag_checkpoint_minimal_scene_verify import validate

class SceneReadinessTests(unittest.TestCase):
 def test_early_loaded_scene(self):validate(1,0,0,0,12,1,2)
 def test_later_ready(self):validate(29,0,0,0,12,1,30)
 def test_no_stage_objects(self):
  with self.assertRaises(AssertionError):validate(1,0,0,0,0,1,2)
 def test_seeded_debris(self):
  with self.assertRaises(AssertionError):validate(1,4,0,0,12,1,2)
 def test_active_debris(self):
  with self.assertRaises(AssertionError):validate(1,0,1,0,12,1,2)
 def test_predamaged_stage(self):
  with self.assertRaises(AssertionError):validate(1,0,0,1,12,1,2)
 def test_changed_rng(self):
  with self.assertRaises(AssertionError):validate(1,0,0,0,12,0,2)
 def test_clock_mismatch(self):
  with self.assertRaises(AssertionError):validate(1,0,0,0,12,1,31)
 def test_deadline(self):
  with self.assertRaises(AssertionError):validate(121,0,0,0,12,1,122)

if __name__=='__main__':unittest.main()
