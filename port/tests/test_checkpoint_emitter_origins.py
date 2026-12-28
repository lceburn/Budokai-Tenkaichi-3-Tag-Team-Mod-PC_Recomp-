import unittest
from tag_checkpoint_emitter_origins import inspect
class Origins(unittest.TestCase):
    birth='checkpoint emitter birth: task=00000001\n'
    origin='checkpoint emitter origin: task=00000001 set=00000002 actor=0 part=3 technique_slot=2\n'
    failure='checkpoint emitter unmapped: task=00000001\n'
    def test_origin(self):
        self.assertEqual(inspect(self.birth+self.origin+self.failure)[0]['origin']['technique_slot'],2)
    def test_reuse(self):
        self.assertIsNone(inspect(self.birth+self.origin+self.birth+self.failure)[0]['origin'])
    def test_missing_birth(self):
        self.assertIsNone(inspect(self.origin+self.failure)[0]['origin'])
    def test_isolated_slots(self):
        self.assertEqual(inspect(self.birth+self.origin+'checkpoint emitter birth: task=00000003\n'+self.failure)[0]['origin']['part'],3)
    def test_missing_origin(self):
        self.assertIsNone(inspect(self.failure)[0]['origin'])

    def test_set_identity(self):
        load='checkpoint emitter set load: set=00000002 owner=00000000 given=00000000 base=00000000 common=1 entry=100\n'
        self.assertEqual(inspect(load+self.birth+self.origin+self.failure)[0]['origin']['resource']['entry'],100)
    def test_set_reuse(self):
        first='checkpoint emitter set load: set=00000002 owner=00000000 given=00000000 base=00000000 common=1 entry=100\n'
        second=first.replace('entry=100','entry=200')
        self.assertEqual(inspect(first+self.birth+self.origin+second+self.failure)[0]['origin']['resource']['entry'],100)
