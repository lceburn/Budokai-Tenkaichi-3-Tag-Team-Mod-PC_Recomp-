import unittest
from tag_checkpoint_receiver_resources_verify import validate

class ReceiverResourcesTests(unittest.TestCase):
 def test_cold_then_reused(self):validate([(4,4,8,4,0),(4,8,8,0,0)],4,2)
 def test_single_cold(self):validate([(10,10,20,10,0)],10,1)
 def test_no_actual_allocation(self):
  with self.assertRaises(AssertionError):validate([(4,8,8,0,0)],4,1)
 def test_scripted_warmup(self):
  with self.assertRaises(AssertionError):validate([(4,4,8,4,1)],4,1)
 def test_missing_layer(self):
  with self.assertRaises(AssertionError):validate([(4,4,7,3,0)],4,1)
 def test_wrong_actor_count(self):
  with self.assertRaises(AssertionError):validate([(4,4,8,4,0)],10,1)
 def test_missing_preparation(self):
  with self.assertRaises(AssertionError):validate([(4,4,8,4,0)],4,2)
 def test_reallocation(self):
  with self.assertRaises(AssertionError):validate([(4,4,8,4,0),(4,4,8,4,0)],4,2)
 def test_wrong_added(self):
  with self.assertRaises(AssertionError):validate([(4,4,8,3,0)],4,1)

if __name__=='__main__':unittest.main()
