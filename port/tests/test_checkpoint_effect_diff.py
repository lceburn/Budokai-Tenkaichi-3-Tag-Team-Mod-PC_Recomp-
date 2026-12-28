import json,unittest
from tag_checkpoint_effect_diff import rng_events,compare_rng,snapshots,compare_effects,compare_at_frames

def event(branch,ordinal,caller,seq=None):
    return f'rng_event frame=91 seq={seq or branch*10+ordinal} branch={branch} kind=1 ordinal={ordinal} phase=6 view=-1 actor=-1 caller={caller:016x} before=0000000000000001 after=0000000000000002 result=00000001'
def record(kind,values):
    return json.dumps(dict(schema=1,type=kind,tick=30,phase=1,values=values+[0]*(13-len(values))))
def graph():
    return '\n'.join([record(0,[4,1,1,2,2,28,1,1]),record(1,[0,0]),
        record(2,[0,0,0,7,14,0,2,3,2,0,1]),record(3,[0,0,3,0,2,3,0,0,0,0,0,0,1]),
        record(4,[0,0,0,0,0,0,0,1,2,0,0,0,1]),record(4,[0,0,1,0,0,0,0,3,4,0,0,0,1])])
class DiffTests(unittest.TestCase):
    def test_different_battle_age_frames_are_explicit(self):
        source=event(1,1,101).replace('frame=91','frame=2327')
        receiver=event(1,1,101).replace('frame=91','frame=1093')
        result=compare_at_frames(source,receiver,[(100,'effect')],2327,1093)
        self.assertTrue(result['ending_random_states_match'])
        self.assertTrue(result['remaining_ordered_callers_match'])
        with self.assertRaises(ValueError):compare_at_frames(source,receiver,[(100,'effect')],1093,1093)
    def test_different_frames_do_not_hide_random_state_changes(self):
        source=event(1,1,101).replace('frame=91','frame=2327')
        receiver=event(1,1,101).replace('frame=91','frame=1093').replace('after=0000000000000002','after=0000000000000003')
        result=compare_at_frames(source,receiver,[(100,'effect')],2327,1093)
        self.assertFalse(result['ending_random_states_match'])
    def test_invalid_cross_age_frame_rejects(self):
        for value in (-1,None,True):
            with self.assertRaises(ValueError):compare_at_frames('', '', [(100,'effect')],value,1)
    def test_latest_rollback_branch(self):
        text='\n'.join([event(1,1,100),event(1,2,100),event(2,1,120)])
        self.assertEqual([e['caller'] for e in rng_events(text,91)],[120])
    def test_partial_or_duplicate_events_reject(self):
        for text in [event(2,2,100),'\n'.join([event(2,1,100),event(2,1,100)])]:
            with self.assertRaises(ValueError):rng_events(text,91)
    def test_wrapper_ordinals_are_per_kind(self):
        text='\n'.join([event(1,1,101,11),event(1,1,201,12).replace('kind=1','kind=6'),event(1,2,101,13)])
        self.assertEqual(len(rng_events(text,91)),3)
    def test_missing_global_sequence_reject(self):
        text='\n'.join([event(1,1,101,11),event(1,2,101,13)])
        with self.assertRaises(ValueError):rng_events(text,91)
    def test_missing_sprite_sequence(self):
        source=rng_events('\n'.join([event(1,1,101),event(1,2,101),event(1,3,201)]),91)
        target=rng_events(event(1,1,201),91)
        result=compare_rng(source,target,[(100,'EftSprAnim_Step'),(200,'particle')])
        self.assertEqual(result['source_only_functions'],['EftSprAnim_Step']);self.assertTrue(result['remaining_ordered_callers_match'])
    def test_extra_or_reordered_sites_not_hidden(self):
        source=rng_events('\n'.join([event(1,1,101),event(1,2,201),event(1,3,301)]),91)
        target=rng_events('\n'.join([event(1,1,301),event(1,2,201)]),91)
        self.assertFalse(compare_rng(source,target,[(100,'sprite'),(200,'particle'),(300,'other')])['remaining_ordered_callers_match'])
    def test_graph_has_explicit_parent_resource_binding(self):
        source=snapshots(graph())[(30,1)];empty=snapshots(record(0,[4,0,0,0,2,28,1,0]))[(30,1)]
        result=compare_effects(source,empty)
        self.assertEqual(result['missing_parent_keys'],[[0,0]])
        self.assertTrue(result['source_sprite_inventory'][0]['parent_links'][0]['resources_match'])
    def test_same_local_ordinal_is_not_resource_identity(self):
        source=snapshots(graph())[(30,1)]
        target=snapshots(graph().replace('[0, 0, 0, 7, 14, 0, 2, 3','[0, 0, 0, 7, 14, 1, 2, 3'))[(30,1)]
        self.assertFalse(compare_effects(source,target)['source_sprite_inventory'][0]['present_on_receiver'])
    def test_unverified_sprite_origin_stays_unknown(self):
        source=snapshots(graph().replace('14, 0, 2, 3, 2, 0, 1','14, 0, 2, 3, 2, 0, 0'))[(30,1)]
        self.assertIsNone(compare_effects(source,source)['source_sprite_inventory'][0]['present_on_receiver'])
    def test_unclassified_parent_handles_remain_explicit(self):
        source=snapshots(graph()+'\n'+record(2,[0,0,0,8,16,1,0,0xffffffff,2,0,0]))[(30,1)]
        unresolved=compare_effects(source,source)['unresolved_source_parent_children']
        self.assertEqual(unresolved[0]['expected_family'],'billboard')
        self.assertFalse(unresolved[0]['active_task_verified'])
    def test_truncated_and_duplicate_graph_reject(self):
        lines=graph().splitlines()
        for text in ['\n'.join(lines[:-1]),'\n'.join(lines+[lines[-1]]),'\n'.join(lines[:2]+[lines[1]]+lines[2:]),graph()+'\n{']:
            with self.assertRaises((ValueError,json.JSONDecodeError)):snapshots(text)
    def test_rng_mutation_or_bad_schema_reject(self):
        for text in [record(0,[4,0,0,0,0,0,0,0]),record(0,[4,0,0,0,0,0,1,0]).replace('"schema": 1','"schema": 2')]:
            with self.assertRaises(ValueError):snapshots(text)
    def test_replayed_snapshot_uses_latest_complete_group(self):
        data=snapshots(record(0,[4,0,0,0,0,0,1,0])+'\n'+graph())
        self.assertEqual(data[(30,1)]['summary'][2],1)
if __name__=='__main__':unittest.main()
