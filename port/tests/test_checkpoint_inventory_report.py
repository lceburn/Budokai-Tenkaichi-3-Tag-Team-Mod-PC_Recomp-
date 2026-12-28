import tempfile,unittest
from pathlib import Path
from tag_checkpoint_inventory_report import report
class InventoryReportTests(unittest.TestCase):
    def setUp(self):
        self.temp=tempfile.TemporaryDirectory();self.addCleanup(self.temp.cleanup);p=Path(self.temp.name);self.log=p/'log';self.map=p/'map'
        self.map.write_text(' 0x000000002066e2d0 gBtlSceneRootClass\n 0x000000002066e300 gEftRayClass\n')
        self.text='checkpoint task inventory: PASS frame=0 lists=1 tasks=1 groups=1 rng_unchanged=1\ncheckpoint task class: frame=0 layer=5 depth=0 class=2066e2d0 parent=00000000 child=1 bits=252 count=1\ncheckpoint task inventory: PASS frame=61 lists=2 tasks=2 groups=2 rng_unchanged=1\ncheckpoint task class: frame=61 layer=5 depth=0 class=2066e2d0 parent=00000000 child=1 bits=252 count=1\ncheckpoint task class: frame=61 layer=3 depth=2 class=2066e300 parent=2066e2d0 child=0 bits=254 count=1\n'
        self.log.write_text(self.text)
    def test_dynamic_class_and_symbol_resolution(self):
        r=report(self.log,self.map);self.assertEqual((r['samples'],r['max_tasks']),(2,2))
        c=next(c for c in r['classes'] if c['name']=='gEftRayClass');self.assertTrue(c['appeared_after_opening']);self.assertEqual(c['frames'],[61])
    def test_missing_rows_rng_changes_and_rejects_fail(self):
        for text in (self.text.rsplit('checkpoint task class:',1)[0],self.text.replace('rng_unchanged=1','rng_unchanged=0'),self.text+'checkpoint task inventory: REJECT'):
            self.log.write_text(text)
            with self.assertRaises(ValueError):report(self.log,self.map)
    def test_unknown_symbols_are_explicit(self):
        self.map.write_text('');self.assertEqual({c['name'] for c in report(self.log,self.map)['classes']},{'UNRESOLVED'})
