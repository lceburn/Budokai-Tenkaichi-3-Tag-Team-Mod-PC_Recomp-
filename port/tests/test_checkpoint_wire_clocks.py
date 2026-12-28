import unittest
from tag_checkpoint_late_entry_verify import validate_clocks

class WireClockChainTests(unittest.TestCase):
 def setUp(self):
  self.clocks=[(4,599,3463),(5,855,3975),(8,1623,5511),(11,2391,7047)]
  self.pubs=[(s,b,t) for s,t,b in self.clocks]
 def check(self,clocks=None,pubs=None,count=4):validate_clocks(self.clocks if clocks is None else clocks,self.pubs if pubs is None else pubs,4,count)
 def test_chain(self):self.check()
 def test_single_late_entry(self):self.check(clocks=self.clocks[:1],count=1)
 def test_missing_clock(self):
  with self.assertRaises(AssertionError):self.check(clocks=self.clocks[:-1])
 def test_unpublished_clock(self):
  with self.assertRaises(AssertionError):self.check(pubs=self.pubs[:-1])
 def test_boundary_drift(self):
  clocks=self.clocks[:-1]+[(11,2391,7048)]
  with self.assertRaises(AssertionError):self.check(clocks=clocks,pubs=[(s,b,t) for s,t,b in clocks])
 def test_tick_drift(self):
  clocks=self.clocks[:-1]+[(11,2392,7047)]
  with self.assertRaises(AssertionError):self.check(clocks=clocks,pubs=[(s,b,t) for s,t,b in clocks])
 def test_repeated_generation(self):
  clocks=self.clocks[:1]+[self.clocks[0]]+self.clocks[2:]
  with self.assertRaises(AssertionError):self.check(clocks=clocks)
 def test_older_generation(self):
  clocks=self.clocks[:1]+[(3,855,3975)]+self.clocks[2:]
  with self.assertRaises(AssertionError):self.check(clocks=clocks,pubs=[(s,b,t) for s,t,b in clocks])
 def test_wrong_minimum(self):
  with self.assertRaises(AssertionError):validate_clocks(self.clocks,self.pubs,6,4)
 def test_first_whole_generation(self):validate_clocks([(2,87,2439)],[(2,2439,87)],2,1)
 def test_first_generation_cannot_claim_late_entry(self):
  with self.assertRaises(AssertionError):validate_clocks([(4,87,2439)],[(4,2439,87)],4,1)
 def test_native_spawn_first_capture(self):
  validate_clocks([(2,57,2379)],[(2,2379,57)],2,1,initial_tick=57)
 def test_native_spawn_older_clock_rejected(self):
  with self.assertRaises(AssertionError):validate_clocks([(2,56,2379)],[(2,2379,56)],2,1,initial_tick=57)
 def test_native_spawn_chain_drift_rejected(self):
  with self.assertRaises(AssertionError):validate_clocks([(2,57,2379),(3,313,2892)],[(2,2379,57),(3,2892,313)],2,2,initial_tick=57)
 def test_bounds(self):
  for tick,boundary in [(0,3463),(2**32,3463),(599,2**32),(True,3463)]:
   clocks=[(4,tick,boundary)]+self.clocks[1:]
   with self.assertRaises(AssertionError):self.check(clocks=clocks,pubs=[(s,b,t) for s,t,b in clocks])

if __name__=='__main__':unittest.main()
