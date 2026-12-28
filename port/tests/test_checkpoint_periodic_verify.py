"""Publication/refusal accounting must remain complete across recovery sessions."""
import unittest
from tag_checkpoint_periodic_verify import validate_events

class PeriodicEventsTests(unittest.TestCase):
 def setUp(self):
  self.pubs=[(2,1000,87),(3,1602,388),(4,2114,644),(5,2626,900)]
  self.attempts=[(1512,343,1000,512),(1542,358,1000,512),(1572,373,1000,512),(1602,388,1000,512),(2114,644,1602,512),(2626,900,2114,512)]
  self.refusals=[(1512,2,1000,1000,1600),(1542,2,1000,1030,1630),(1572,2,1000,1060,1660)]
 def check(self,attempts=None,pubs=None,refusals=None):
  validate_events(self.attempts if attempts is None else attempts,self.pubs if pubs is None else pubs,self.refusals if refusals is None else refusals,True)
 def test_resumed_publication(self):self.check()
 def test_later_refusal_preserves_latest(self):
  self.check(attempts=self.attempts+[(3138,1156,2626,512),(3168,1171,2626,512)],pubs=self.pubs+[(6,3168,1171)],refusals=self.refusals+[(3138,5,2626,2600,3200)])
 def test_unaccounted_attempt(self):
  with self.assertRaises(AssertionError):self.check(refusals=self.refusals[:-1])
 def test_publish_and_refuse(self):
  with self.assertRaises(AssertionError):self.check(refusals=self.refusals+[(1602,2,1000,1100,1700)])
 def test_wrong_retained_generation(self):
  with self.assertRaises(AssertionError):self.check(refusals=self.refusals[:2]+[(1572,3,1000,1060,1660)])
 def test_stale_previous_generation(self):
  with self.assertRaises(AssertionError):self.check(attempts=self.attempts[:-1]+[(2626,900,1000,512)])
 def test_frozen_source(self):
  with self.assertRaises(AssertionError):self.check(refusals=[(r[0],r[1],r[2],1000,1600) for r in self.refusals])
 def test_duplicate_refusal(self):
  with self.assertRaises(AssertionError):self.check(refusals=self.refusals+[self.refusals[-1]])
 def test_unblocked_publications(self):
  validate_events([(1512,343,1000,512),(2024,599,1512,512)],[(2,1000,87),(3,1512,343),(4,2024,599)],[],False)
 def test_terminal_pending_tail(self):
  validate_events(self.attempts+[(3138,1156,2626,512)],self.pubs,self.refusals,True,3138)
 def test_pending_cannot_hide_earlier_gap(self):
  with self.assertRaises(AssertionError):validate_events(self.attempts,self.pubs,self.refusals[:-1],True,1572)
 def test_pending_cannot_also_publish(self):
  with self.assertRaises(AssertionError):validate_events(self.attempts,self.pubs,self.refusals,True,2626)
 def test_native_spawn_capture_and_schedule(self):
  validate_events([(2891,313,2379,512),(3403,569,2891,512)],[(2,2379,57),(3,2891,313),(4,3403,569)],[],initial_tick=57)
 def test_native_spawn_wrong_start_rejected(self):
  with self.assertRaises(AssertionError):validate_events([(2891,313,2379,512)],[(2,2379,57),(3,2891,313)],[],initial_tick=58)
 def test_native_spawn_schedule_drift_rejected(self):
  with self.assertRaises(AssertionError):validate_events([(2891,314,2379,512)],[(2,2379,57),(3,2891,314)],[],initial_tick=57)
 def test_missing_serial(self):
  with self.assertRaises(AssertionError):self.check(pubs=self.pubs[:-1]+[(6,2626,900)])

if __name__=='__main__':unittest.main()
