"""Cold description-driven ordinary-shot restoration; trusted local files only."""
import argparse
import json
import pathlib
import re
import struct
import subprocess
import sys
import time,uuid
p = argparse.ArgumentParser()
p.add_argument("--combined-impact-restore",action="store_true",help="Reconstruct decoded impact-only effect plans in private native pools")
p.add_argument("--effect-plan",action="store_true",help="Validate the impact-aware combined effect block without applying it")
p.add_argument("--battle-plan",action="store_true",help="Preflight core, controls and impact effects at one post-update boundary")
p.add_argument("--whole-live",action="store_true",help="Confirm and deliver the whole packet to a fresh spectator while the original match continues")
p.add_argument("--whole-transfer",action="store_true",help="Trusted-file same-frame source/guest checkpoint handoff; guest retains final native apply")
p.add_argument("--whole-apply",action="store_true",help="Restricted prepared-target native whole-plan round-trip; always rolls back")
p.add_argument("--impact-restore",action="store_true",help="Test isolated fresh native impact-parent pools using already-local children")
p.add_argument("--frame-audit",action="store_true",help="Enable read-only end-of-update inspection on the source host only")
p.add_argument("--fresh-apply",action="store_true",help="Second observer restores a genuinely later active checkpoint and replays in the running room")
p.add_argument("--fresh-publish",action="store_true",help="Publish a confirmed newer checkpoint/tail; second observer verifies TCP delivery only")
p.add_argument("--fresh-publish-reject",action="store_true",help="Corrupt private publication copy and require old generation to survive")
p.add_argument("--concurrent",action="store_true",help="Prewarm independent receivers while a paced source runs; same-host file bridge, not source-room admission")
p.add_argument("--apply-feed",action="store_true",help="Apply the recorded network feed through real native inputs in fresh receivers; sequential phases, not live admission")
p.add_argument("--moving-feed",action="store_true",help="Follow rolling confirmed input batches while source advances; does not apply them to the guest simulation")
p.add_argument("--feed-expiry",action="store_true",help="Delay the moving-feed consumer beyond retained history; require a clean stale rejection")
p.add_argument("--wire-delivery",action="store_true",help="Deliver source checkpoint/tail over room TCP, then use only received artifacts for fresh receiver restoration")
p.add_argument("--live-tail",action="store_true",help="Capture at the boundary while source runs, then feed its confirmed input tail to fresh test receivers")
p.add_argument("--boundary-only",action="store_true",help="Receive one boundary with no future state/RNG oracle; compare independent catch-up observations")
p.add_argument("--exe", type=pathlib.Path, default=pathlib.Path("port/build/bt3.exe"))
p.add_argument("--fresh-capture-tail",action="store_true",help="Capture a newer candidate tail from the continuing confirmed history; no wire activation")
p.add_argument("--fresh-capture-cancel",action="store_true",help="Cancel a valid pending candidate before confirmation; no final file may appear")
p.add_argument("--capture-interval",type=int,choices=(150,),help="Prepared repeated capture after rejecting tick 60; one pinned observer")
p.add_argument("--fresh-capture-reject",action="store_true",help="Require an unsupported current-state candidate to be rejected without changing the live replica")
p.add_argument("--fresh-capture-tick",type=int,default=0,help="Capture all nine CURRENT supported sections at a later native boundary; do not activate on wire")
p.add_argument("--generation-rotate",action="store_true",help="Rotate sender version mid-transfer without claiming a fresh world capture")
p.add_argument("--observer-interrupt",type=float,default=0,help="Suspend only the observer native process during replay")
p.add_argument("--observer-expire",action="store_true",help="Expect refresh-required disconnection after a long observer suspension")
p.add_argument("--observer-follow",action="store_true",help="Continue TCP replay past the independently verified native endpoint")
p.add_argument("--observer-apply",action="store_true",help="With observer-bootstrap, restore TCP memory and compare held native continuation")
p.add_argument("--observer-bootstrap-reject",action="store_true",help="With observer-bootstrap, leave the source gate disabled and verify safe refusal")
p.add_argument("--observer-bootstrap",action="store_true",help="Private source-room observer preload/transport/permission/detach test; no simulation apply")
p.add_argument("--data", type=pathlib.Path, required=True)
p.add_argument("--fighters", type=int, choices=(4,10), default=4, help="Prepared fighter count; two connected clients control the test room")
p.add_argument("--counts", default="0,1,7")
p.add_argument("--label", default="checkpoint-disc-build")
p.add_argument("--base-port", type=int, default=17559)
p.add_argument("--lag", action="store_true")
p.add_argument("--fault", action="store_true", help="Verify a failed real constructor attempt leaves local state intact before retry")
p.add_argument("--preroll", type=int, choices=(0,1,2), default=0, help="1 reproduces the earlier whole-battle fixture; 2 initializes all shot hit parameters")
p.add_argument("--view", choices=("game","free","overview"))
p.add_argument("--late-rng-trace", nargs="?", const=1, type=int, choices=(1,2), default=0, help="Capture RNG callers at tick 60 (1) or 120 (2)")
p.add_argument("--rng-trace", action="store_true")
p.add_argument("--aura-restore", action="store_true", help="Restore the prepared aura subsystem alongside shots (trusted local experiment only)")
p.add_argument("--stage-rigid", action="store_true", help="Also reconstruct the stage-debris physics pool and verify continuation/reuse")
p.add_argument("--stage-objects", choices=("damage","broken","falling"), help="Restore prepared map-object state after native damage, settled destruction or a real ongoing break")
p.add_argument("--roster", action="store_true", help="Restore the combined prepared fighter group after a different recipient movement history")
p.add_argument("--source-ki-charge", action="store_true", help="Capture native charged ki blast action 0xAF instead of source melee")
p.add_argument("--particle-pool", action="store_true", help="Round-trip actual local general particles before the checkpoint; does not reconstruct emitter tasks")
p.add_argument("--emitter-resources", action="store_true", help="Transfer checked charged-emitter resource keys; resolve into local assets without creating tasks")
p.add_argument("--emitter-runtime", action="store_true", help="Round-trip prepared source emitter numeric runtime; does not create receiver tasks")
p.add_argument("--emitter-bundle", action="store_true", help="Transfer emitter runtime/pool/RNG and reconstruct in a private receiver pool; not live apply")
p.add_argument("--emitter-ctor", action="store_true", help="Test real constructors in a private empty target; leaves live pools unchanged")
p.add_argument("--source-attack", action="store_true", help="Capture a properly prepared source melee attack and restore it into an idle recipient")
p.add_argument("--attack-history", action="store_true", help="Recipient plays a real melee action before restoring the different source state")
p.add_argument("--combined", action="store_true", help="Receiver reads one validated archive instead of component sidecar files")
p.add_argument("--capture-divergence", action="store_true", help="Exit 2 on the known import mismatch; never label that a passing restore")
p.add_argument("--emitter-live", action="store_true", help="Reconstruct emitters in actual empty receiver pool; parent/sprite restore still pending")
p.add_argument("--effect-audit", action="store_true", help="Read-only charged-parent/sprite graph inventory at the checkpoint and first continuation frames")
p.add_argument("--charge-graph", action="store_true", help="Rebuild the checked charged parent, animated sprite and billboard children in the actual receiver")
p.add_argument("--battle-archive", action="store_true", help="Load every supported core/effect input exclusively from one fully preflighted archive")
p.add_argument("--observer-restore-fault",type=int,choices=range(0,9),default=6,help="Observer restore injection stage; zero retains undo protection without artificial failure")
p.add_argument("--later-battle-undo",type=int,choices=(7,8),help="Fail only the later observer after binding or clock setup")
p.add_argument("--battle-undo", type=int, choices=range(1,9), help="Inject one apply failure at effects/shots/roster/rigid/objects/aura/input binding/later clock, undo and retry")
p.add_argument("--companion-attack", action="store_true", help="Restore actor 2 in a native melee action alongside the charging actor")
p.add_argument("--history-frames", type=int, default=0, help="Idle battle lead-in before the directed fixture (0..3600)")
p.add_argument("--receiver-history-frames", type=int, help="Different receiver lead-in; defaults to source lead-in")
p.add_argument("--continue-until", type=int, default=120, help="Observe canonical state through 1200, 1800 for repeated recovery, or 2400/3000/3600 for streaming; default 120 disables the tail")
p.add_argument("--companion-action", choices=("melee","standing-smash","dash-smash"), default="melee", help="Native action restored on actor 2; requires --companion-attack")
p.add_argument("--auto-verify",action="store_true",help="Fresh whole spectator uses host state verification without a release file")
p.add_argument("--auto-verify-bad",action="store_true",help="Negative fixture: submit an incorrect state fingerprint; native spectator must refuse activation")
p.add_argument("--auto-refresh",action="store_true",help="Pre-apply expiry requests a newer whole checkpoint on the same connection")
p.add_argument("--refresh-hold-ms",type=int,default=12000,help="Directed pre-apply delay used only by the refresh fixture")
p.add_argument("--mid-reapply",action="store_true",help="Reapply the same verified whole packet after the spectator has advanced; not generation refresh")
p.add_argument("--mid-refresh",action="store_true",help="Stage a newer packet after controlled active-replay expiry, then reapply")
p.add_argument("--pressure-refresh",action="store_true",help="Choose the native recovery hold from measured input/history pressure")
p.add_argument('--periodic-capture',action='store_true',help='Autonomous source attempt intervals with eligibility retry; two replacements in this fixture')
p.add_argument('--capture-blocker',action='store_true',help='Real native unsupported flash task spans the first scheduled source capture')
p.add_argument('--repeat-recovery',action='store_true',help='Two pressure-driven recoveries on one spectator connection; consumer paced after first restore')
p.add_argument('--stream-recovery',action='store_true',help='Streaming publication/recovery gates through tick 2400/3000/3600; repeat mode paces at least three recoveries')
p.add_argument('--late-entry-generation',type=int,choices=(2,4,6),help='Start the newcomer only after this periodic generation; verified wire clock, no directed recovery')
p.add_argument('--self-prepare-resources',action='store_true',help='Prepare receiver layers on demand from local descriptors; disable scripted source-action warmup')
p.add_argument('--natural-producer',action='store_true',help='Retain native source spawn poses and starting actions instead of forcing fixture placement/idle')
p.add_argument('--minimal-scene',action='store_true',help='Use validated engine scene readiness; bypass receiver scripted pose, damage, debris and shot fixtures')
a = p.parse_args()
if a.continue_until in (2400,3000,3600):assert a.stream_recovery
if a.natural_producer:assert a.minimal_scene and a.whole_live and a.periodic_capture and a.stream_recovery
if a.minimal_scene:assert a.self_prepare_resources and a.late_entry_generation and a.receiver_history_frames==0
if a.self_prepare_resources:assert a.late_entry_generation and a.whole_live
if a.late_entry_generation==2:assert a.self_prepare_resources
if a.late_entry_generation:assert a.stream_recovery and a.periodic_capture and not a.capture_blocker
if a.stream_recovery:assert (a.repeat_recovery or a.late_entry_generation) and a.continue_until in (2400,3000,3600)
if a.repeat_recovery:assert a.periodic_capture and (not a.capture_blocker or a.stream_recovery)
if a.capture_blocker:assert a.periodic_capture
if a.periodic_capture:assert a.pressure_refresh
if a.pressure_refresh:assert a.mid_refresh
if a.mid_refresh:assert a.mid_reapply and not a.auto_refresh
if a.mid_reapply:assert a.auto_verify and a.whole_live and not a.auto_refresh
if a.auto_refresh:assert 9000<=a.refresh_hold_ms<=15000
if a.auto_refresh:assert a.auto_verify and a.whole_live and a.fresh_apply
if a.auto_verify_bad:assert a.auto_verify
if a.auto_verify:assert a.whole_live and a.fresh_apply
if a.fresh_publish:assert a.fresh_capture_tail and not a.generation_rotate
if a.fresh_publish_reject:assert a.fresh_publish
if a.fresh_apply:assert a.fresh_publish and not a.fresh_publish_reject and (a.whole_live or a.capture_interval or a.fresh_capture_tick in (35,60,300)) and a.observer_apply and a.observer_follow
if a.boundary_only:assert a.battle_archive and a.continue_until>=120
if a.concurrent:assert a.apply_feed and a.history_frames==617 and a.receiver_history_frames==0
if a.apply_feed:assert a.moving_feed and not a.feed_expiry and (a.continue_until in (900,1200,1800,2400,3000,3600) if a.observer_follow else a.continue_until==600)
if a.feed_expiry:assert a.moving_feed
if a.moving_feed:assert a.wire_delivery
if a.wire_delivery:assert a.live_tail
if a.live_tail:assert a.boundary_only and (a.continue_until==120 or a.apply_feed)
companion_action={"melee":112,"standing-smash":75,"dash-smash":85}[a.companion_action]
if a.companion_action!="melee":assert a.companion_attack
assert 120<=a.continue_until<=1200 or (a.continue_until in (1800,2400,3000,3600) and (a.repeat_recovery or a.late_entry_generation))
if a.continue_until>120 or a.boundary_only:assert a.battle_archive,"Continuation requires all supported groups"
assert 0<=a.history_frames<=3600
if a.receiver_history_frames is None:a.receiver_history_frames=a.history_frames
assert 0<=a.receiver_history_frames<=3600
if a.companion_attack:assert a.roster and a.source_ki_charge,"Companion fixture combines charge and prepared melee"
if a.battle_undo:
    assert a.battle_archive,"Undo fixture requires unified archive"
if a.battle_archive:
    assert a.charge_graph and a.combined,"Battle archive requires all core and charged-effect groups"
if a.charge_graph:
    assert a.emitter_live and a.effect_audit,"Charge graph requires live-pool and graph audit checks"
if a.effect_audit:
    assert a.source_ki_charge,"Effect audit requires the directed charged-source fixture"
if a.emitter_live:
    assert a.emitter_bundle,"Live-pool diagnostic requires checked bundle"
if a.emitter_bundle:
    assert a.emitter_runtime,"Emitter bundle requires checked runtime/resources"
if a.emitter_ctor:
    assert a.emitter_runtime,"Emitter constructor fixture requires checked runtime/resources"
if a.emitter_runtime:
    assert a.emitter_resources,"Emitter-runtime fixture requires resource identity checks"
if a.emitter_resources:
    assert a.source_ki_charge and a.particle_pool,"Emitter-resource fixture requires charged-source and particle-pool checks"
if a.source_ki_charge:
    assert not a.source_attack,"Choose one source action profile"
    a.source_attack=True
if a.source_attack:
    assert a.roster and not a.attack_history,"Source-attack profile requires roster and excludes recipient attack history"
if a.attack_history:
    assert a.roster,"Attack history requires the roster fixture"
if a.roster:
    assert a.preroll==2,"Roster continuation fixture requires whole-battle preroll"
if a.combined:
    assert a.roster and a.stage_objects and a.stage_rigid and a.aura_restore,"Combined input requires all five supported groups"
if a.stage_rigid:
    assert a.preroll==2 and a.aura_restore,"Stage-debris fixture requires initialized whole-battle preroll and aura restoration"
if a.stage_objects:
    assert a.stage_rigid,"Stage-object fixture requires the debris and aura checkpoint sections"
if a.whole_live:
    assert a.whole_apply and a.battle_plan and a.combined_impact_restore and a.observer_apply and (a.fresh_apply or a.fresh_publish_reject) and a.fresh_capture_tick==87 and not a.whole_transfer and not a.capture_interval
if a.whole_transfer:
    assert a.whole_apply and a.frame_audit and a.battle_plan and a.combined_impact_restore and a.observer_bootstrap and a.observer_apply and a.continue_until>120,"Whole transfer needs explicit whole-plan and independently compared continuation diagnostics"
counts = [int(x) for x in a.counts.split(",")]
assert counts and all(0 <= n <= 12 for n in counts)
assert re.fullmatch(r"[A-Za-z0-9_-]+", a.label) and 1 <= a.base_port <= 65535-4*len(counts)
root = pathlib.Path(__file__).resolve().parents[2]
base = [sys.executable, str(root/"port/tests/tag_online_runtime.py"), "--bt4", "--exe", str(a.exe.resolve()), "--data", str(a.data.resolve()),
        "--players", "2", "--size", "2,2" if a.fighters==4 else "5,5", "--case", "103", "--frames", str(1800+max(a.history_frames,a.receiver_history_frames)*(2 if a.continue_until>120 else 1)+2*max(0,a.continue_until-120)), "--timeout", str(120+(max(a.history_frames,a.receiver_history_frames)+max(0,a.continue_until-120))//10), "--input", "--input-spread",
        "--env", "BT3_WARRIOR_MODELS=0", "--env", "BT3_CHECKPOINT_DISC_BUILD_TEST=1", "--env", "BT3_CHECKPOINT_DISC_POOL_TEST=1"]
empty_mods=root/"port/build/checkpoint-probe/no-camera-mods"
empty_mods.mkdir(parents=True,exist_ok=True)
base += ["--env","BT3_MODS="+str(empty_mods),"--env","BT3_MODS_SETTINGS="]
if a.battle_archive:
    base += ["--env","BT3_CHECKPOINT_CONTROL_TEST=1"]
if a.live_tail:
    frames=base.index("--frames")+1;base[frames]=str(int(base[frames])+(2560 if a.wire_delivery and not a.apply_feed else 512))
if a.continue_until>120 or a.boundary_only:base += ["--env","BT3_CHECKPOINT_CONTINUE_UNTIL="+str(a.continue_until)]
if a.preroll:
    base += ["--env","BT3_CHECKPOINT_DISC_BUILD_PREROLL="+str(a.preroll)]
if a.aura_restore:
    base += ["--env","BT3_CHECKPOINT_AURA_RESTORE=1"]
if a.stage_rigid:
    base += ["--env","BT3_CHECKPOINT_STAGE_RIGID=1"]
if a.stage_objects:
    base += ["--env","BT3_CHECKPOINT_STAGE_OBJECTS="+str({"damage":1,"broken":2,"falling":3}[a.stage_objects])]
if a.late_rng_trace:
    assert a.rng_trace
    base += ["--env","BT3_CHECKPOINT_RNG_LATE_TRACE="+str(a.late_rng_trace)]
if a.source_attack:
    base += ["--env","BT3_CHECKPOINT_SOURCE_ATTACK="+str(175 if a.source_ki_charge else 112)]
if a.particle_pool:
    base += ["--env","BT3_CHECKPOINT_PARTICLE_POOL_TEST=1"]
if a.emitter_runtime:
    base += ["--env","BT3_CHECKPOINT_EMITTER_RUNTIME_TEST=1"]
if a.emitter_live:
    base += ["--env","BT3_CHECKPOINT_EMITTER_LIVE_TEST=1"]
if a.emitter_ctor:
    base += ["--env","BT3_CHECKPOINT_EMITTER_CTOR_TEST=1"]
if a.attack_history:
    base += ["--env","BT3_CHECKPOINT_ATTACK_HISTORY=1"]
if a.roster:
    base += ["--env","BT3_CHECKPOINT_ROSTER=1"]
if a.companion_attack:
    base += ["--env","BT3_CHECKPOINT_COMPANION_ATTACK="+str(companion_action)]
if a.view:
    base += ["--env","BT3_CHECKPOINT_DISC_BUILD_VIEW="+str({"game":0,"free":1,"overview":3}[a.view])]
if a.lag:
    base.append("--lag")
if a.fault:
    base += ["--env", "BT3_CHECKPOINT_DISC_BUILD_FAILURE_TEST=1"]

def validate_export(paths,out,count,label):
    if a.charge_graph:
        graphs=[pathlib.Path(str(path)+".chargegraph").read_bytes() for path in paths.values()]
        assert graphs[0]==graphs[1],"Paired source charged-effect graphs differ"
        assert graphs[0][:8]==b"TCCHRG01" and struct.unpack_from("<I",graphs[0],8)[0]==len(graphs[0])
        assert struct.unpack_from("<III",graphs[0],64)==(1,3,2),"Directed charge fixture must include the parent, sprite, two billboards and two emitters"
        print("Source charge graphs match:",len(graphs[0]),"bytes",flush=True)
    if a.emitter_resources:
        resource_keys=[pathlib.Path(str(path)+".emitres").read_bytes() for path in paths.values()]
        assert resource_keys[0]==resource_keys[1],"Paired source emitter resource keys differ"
        assert resource_keys[0][:8]==b"TCERTR01" and struct.unpack_from("<I",resource_keys[0],12)[0]>0
    if a.emitter_bundle:
        bundles=[pathlib.Path(str(path)+".emitbundle").read_bytes() for path in paths.values()]
        assert bundles[0]==bundles[1],"Paired source emitter runtime/pool/RNG bundles differ"
        packet=bundles[0]
        assert packet[:8]==b"TCEBND01" and struct.unpack_from("<I",packet,8)[0]==len(packet)
        emitters=struct.unpack_from("<I",packet,12)[0]
        assert 0<emitters<=60 and struct.unpack_from("<I",packet,64+emitters*572+24)[0]>0
        print("Source emitter bundles match:",len(packet),"bytes; "+("actual receiver pool" if a.emitter_live else "private receiver construction only"),flush=True)
    blobs=[path.read_bytes() for path in paths.values()]
    for blob in blobs:
        record=5144+count*340
        assert blob[:8]==b"TCDB0001" and len(blob)==32+9*record
        assert struct.unpack_from("<II",blob,8)==(len(blob),count)
        assert struct.unpack_from("<II",blob,24)==(record,9)
    assert blobs[0]==blobs[1],"Paired source descriptions differ"
    if a.aura_restore:
        aura=[pathlib.Path(str(path)+".aura").read_bytes() for path in paths.values()]
        assert aura[0]==aura[1],"Paired source aura descriptions differ"
        assert aura[0][:8]==b"TCAJ0002" and len(aura[0])==24+9*struct.unpack_from("<I",aura[0],8)[0]
    if a.stage_rigid:
        rigid=[pathlib.Path(str(path)+".rigid").read_bytes() for path in paths.values()]
        assert rigid[0]==rigid[1],"Paired source debris descriptions differ"
        assert rigid[0][:8]==b"TCRJ0001" and len(rigid[0])==24+10*struct.unpack_from("<I",rigid[0],8)[0]
    if a.stage_objects:
        objects=[pathlib.Path(str(path)+".objects").read_bytes() for path in paths.values()]
        assert objects[0]==objects[1],"Paired source map-object descriptions differ"
        assert objects[0][:8]==b"TCSJ0001" and len(objects[0])==24+10*struct.unpack_from("<I",objects[0],8)[0]
    if a.roster:
        roster=[pathlib.Path(str(path)+".roster").read_bytes() for path in paths.values()]
        assert roster[0]==roster[1],"Paired source fighter groups differ"
        assert roster[0][:8]==b"TCRF0002" and struct.unpack_from("<I",roster[0],8)[0]==len(roster[0])
        if a.source_ki_charge:
            # Trusted fixture output: verify actual animation layers, not the
            # prepared melee record (which action 0xAF does not use).
            first, length=struct.unpack_from("<II",roster[0],32)
            actor=roster[0][first+32:first+length]
            assert struct.unpack_from("<I",actor,32+32+115*4)[0]==175
            animation=actor.index(b"TCANI001")
            layer=animation+32+8*4+36*4
            observed=[]
            # ChargedKiBlastHandler uses wind-up+3 or wind-up+6 for
            # pitch (BtlAct_SetPitchMotion); both directions are valid.
            for expected_motions in ((0x7b,),(0x7e,0x81)):
                present, size=struct.unpack_from("<II",actor,layer)
                motion=struct.unpack_from("<I",actor,layer+12)[0]&65535
                assert present==1 and size>0 and motion in expected_motions
                observed.append(motion);layer+=156+size
            print("Source charged-ki fixture verified: action 175, wind-up",observed[0],"secondary pitch layer",observed[1],flush=True)

    if a.companion_attack:
        first,length=struct.unpack_from("<II",roster[0],32)
        packet=roster[0][first:first+length]
        offset=32
        for _ in range(2):
            size=struct.unpack_from("<I",packet,offset+24)[0]
            assert size>=32 and offset+size<=len(packet)
            offset+=size
        size=struct.unpack_from("<I",packet,offset+24)[0]
        actor=packet[offset+32:offset+size]
        actual=struct.unpack_from("<I",actor,32+115*4)[0]
        assert actual==companion_action,("Companion action did not enter",actual,companion_action)
        animation=actor.index(b"TCANI001")
        motion=struct.unpack_from("<I",actor,animation+32+8*4+36*4+12)[0]&65535
        expected={75:(0x4a,0x4b,0x4c),85:(0x5f,0x60,0x61)}
        if companion_action in expected:assert motion in expected[companion_action],("Companion motion",motion)
        print("Source companion verified: action",actual,"motion",motion,flush=True)
    if a.combined:
        from tag_checkpoint_archive import encode
        archives=[encode(path) for path in paths.values()]
        assert archives[0]==archives[1],"Paired source combined archives differ"
        for role,blob in zip(paths,archives):
            (out/(role+".combined")).write_bytes(blob)
        print("Combined archive prepared:",len(archives[0]),"bytes; import sidecar path deliberately absent",flush=True)
        if a.battle_archive:
            from tag_checkpoint_battle_archive import encode as battle_encode
            controls=[pathlib.Path(str(path)+".control").read_bytes() for path in paths.values()]
            assert controls[0]==controls[1],"Paired source member/target controls differ"
            full=[battle_encode(path) for path in paths.values()]
            assert full[0]==full[1],"Paired full prepared-battle archives differ"
            for role,blob in zip(paths,full):(out/(role+".battle")).write_bytes(blob)
            print("Single battle archive prepared:",len(full[0]),"bytes; all core/effect sidecars absent on import",flush=True)
            if a.boundary_only:
                from tag_checkpoint_snapshot import encode as snapshot_encode
                snapshots=[snapshot_encode(blob) for blob in full]
                assert snapshots[0]==snapshots[1],"Paired boundary states differ"
                for role,blob in zip(paths,snapshots):(out/(role+".boundary")).write_bytes(blob)
                print("Boundary-only input:",len(snapshots[0]),"bytes; no future samples or late RNG oracle",flush=True)
                if a.live_tail:
                    live=[(out/(role+".live.boundary")).read_bytes() for role in paths]
                    tails=[(out/(role+".inputs")).read_bytes() for role in paths]
                    assert live==snapshots,"Live boundary capture differs from independently extracted initial state"
                    assert tails[0]==tails[1],"Confirmed source input tails differ"
                    assert tails[0][:8]==b"TCLTAIL1" and struct.unpack_from("<I",tails[0],12)[0]==256
                    from tag_checkpoint_input_tail import inspect as inspect_tail
                    assert inspect_tail(tails[0],live[0])["count"]==256
                    from tag_checkpoint_archive import checksum
                    assert struct.unpack_from("<Q",tails[0],48)[0]==checksum(live[0]),"Tail is not bound to this snapshot"
                    if a.wire_delivery and not a.observer_bootstrap_reject:
                        assert (out/"wire.boundary").read_bytes()==live[0],"TCP-delivered checkpoint differs"
                        assert (out/"wire.inputs").read_bytes()==tails[0],"TCP-delivered input tail differs"
                        print("TCP delivery verified byte-for-byte; receiver expiry expected, no completed receiver restore claimed" if a.observer_expire else "TCP delivery verified byte-for-byte; native observer replay independently checked" if a.observer_apply else "TCP delivery verified byte-for-byte; no checkpoint applied by bootstrap observer" if a.observer_bootstrap else "TCP delivery verified byte-for-byte; fresh restore uses only received artifacts",flush=True)
                    if a.moving_feed and not a.observer_bootstrap_reject and not a.observer_expire:
                        if a.feed_expiry:
                            assert not (out/"guest.feed").exists(),"Expired rows were written"
                            print("Expired moving feed rejected without accepting rows; fresh checkpoint still required",flush=True)
                        else:
                            from tag_checkpoint_feed import inspect_stream
                            sent=(out/"host.feed").read_bytes();received=(out/"guest.feed").read_bytes()
                            assert (sent.startswith(received) and len(sent)-len(received)<=2996) if a.observer_follow else sent==received,"Moving input feed differs over TCP"
                            report=inspect_stream(received,live[0],tails[0])
                            assert (report["rows"]>2080 if a.observer_follow else report["rows"]==1024) and report["head_advance"]>120 and report["caught_heads"]>=2 and report["oldest"]>report["boundary"]+1
                            print("Moving feed verified against source bytes:",report,flush=True)
                    print("Live source capture and confirmed tail verified:",len(live[0]),"snapshot bytes;",len(tails[0]),"input bytes",flush=True)

for ordinal, count in enumerate(counts):
    label = a.label + "-" + str(count)
    out = root/"port/build/tag-online"/label
    out.mkdir(parents=True, exist_ok=True)
    paths = {role: out/(role+".trace") for role in ("host", "guest")}
    concurrent_source=None;run_nonce=uuid.uuid4().hex[:16]
    if a.concurrent:
        for name in ('source.live','source.live.part','source.finish','receiver.finish','receiver.release'):(out/name).unlink(missing_ok=True)
    for phase in (("export",) if a.observer_bootstrap else ("export", "import")):
        cmd = base + ["--port", str(a.base_port+ordinal*4+(2 if phase=="import" else 0)), "--label", label+"-"+phase]
        if a.combined_impact_restore:cmd += ["--client-env","host:BT3_CHECKPOINT_COMBINED_IMPACT_RESTORE_TEST=1","--expect","host:checkpoint combined impact restore: PASS","--reject","host:checkpoint combined impact restore: FAIL"]
        if a.effect_plan:cmd += ["--client-env","host:BT3_CHECKPOINT_EFFECT_PLAN_TEST=1","--expect","host:checkpoint combined effects: PASS impacts=1"]
        if a.battle_plan:cmd += ["--client-env","host:BT3_CHECKPOINT_BATTLE_PLAN_TEST=1","--expect","host:checkpoint whole battle preflight: PASS"]
        if a.whole_apply:cmd += ["--client-env","host:BT3_CHECKPOINT_WHOLE_APPLY_TEST=1","--expect","host:checkpoint whole native roundtrip: PASS stage=7 fault=0","--reject","host:checkpoint whole native roundtrip: FAIL"]
        if a.impact_restore:cmd += ["--client-env","host:BT3_CHECKPOINT_IMPACT_RESTORE_TEST=1","--expect","host:checkpoint impact native pool: PASS","--reject","host:checkpoint impact native pool: FAIL"]
        if a.frame_audit:cmd += ["--client-env","host:BT3_CHECKPOINT_FRAME_AUDIT=1","--reject","host:checkpoint update-end audit: FAIL"]
        if a.whole_transfer:
            whole_file=out/'whole.packet'
            whole_file.unlink(missing_ok=True);whole_file.with_suffix('.packet.part').unlink(missing_ok=True)
            cmd += ["--client-env","host:BT3_CHECKPOINT_WHOLE_OUT="+str(whole_file),"--client-env","guest:BT3_CHECKPOINT_WHOLE_IN="+str(whole_file)]
            for flag in ("FRAME_AUDIT","WHOLE_APPLY_TEST","BATTLE_PLAN_TEST","COMBINED_IMPACT_RESTORE_TEST","EFFECT_PLAN_TEST"):
                cmd += ["--client-env","guest:BT3_CHECKPOINT_"+flag+"=1"]
            cmd += ["--expect","host:checkpoint whole transfer: PASS role=sender", "--expect","guest:checkpoint whole transfer: PASS role=receiver", "--expect","guest:checkpoint whole retained: PASS", "--reject","guest:checkpoint whole retained: FAIL", "--reject","guest:checkpoint whole transfer: FAIL", "--reject","guest:checkpoint whole native roundtrip: FAIL", "--reject","guest:checkpoint update-end audit: FAIL"]
        if a.concurrent:
            cmd += ["--finish-file",str(out/("source.finish" if phase=="export" else "receiver.finish"))]
            if phase=="export":cmd += ["--paced","--client-env","host:BT3_CHECKPOINT_LIVE_OUT="+str(out/"source.live"),"--client-env","host:BT3_CHECKPOINT_RUN_NONCE="+run_nonce]
            elif "--lag" in cmd:cmd.remove("--lag")
        history=a.history_frames if phase=="export" else a.receiver_history_frames
        cmd += ["--env","BT3_CHECKPOINT_HISTORY_FRAMES="+str(history)]
        if a.boundary_only:cmd += ["--env","BT3_CHECKPOINT_BOUNDARY_ONLY=1"]
        if a.wire_delivery and phase=="export":
            for suffix in (".boundary",".inputs",".boundary.part",".inputs.part"):(out/("wire"+suffix)).unlink(missing_ok=True)
            cmd += ["--client-env","host:BT3_CHECKPOINT_WIRE_SEND=1","--client-env","guest:BT3_CHECKPOINT_WIRE_RECEIVE="+str(out/"wire"),"--expect","host:checkpoint wire: ACK PASS","--expect","guest:checkpoint wire: RECEIVE PASS","--reject","host:checkpoint wire: REJECT","--reject","guest:checkpoint wire: REJECT","--reject","host:checkpoint wire: TIMEOUT"]
        if a.moving_feed and phase=="export":
            for name in ("host.feed","guest.feed"):(out/name).unlink(missing_ok=True)
            cmd += ["--client-env","host:BT3_CHECKPOINT_FEED_SEND=1","--client-env","host:BT3_CHECKPOINT_FEED_AUDIT="+str(out/"host.feed"),"--client-env","guest:BT3_CHECKPOINT_FEED_RECEIVE="+str(out/"guest.feed"),"--client-env","guest:BT3_CHECKPOINT_FEED_DELAY_FRAMES="+str(700 if a.feed_expiry else 32),"--reject","host:checkpoint feed: REJECT","--reject","guest:checkpoint feed: REJECT"]
            if a.feed_expiry:
                cmd += ["--expect","host:checkpoint feed: STALE", "--expect","guest:checkpoint feed: NEEDS NEW CHECKPOINT","--reject","guest:checkpoint feed: DELIVERY FOLLOW PASS"]
            else:
                cmd += ["--expect","guest:checkpoint feed: DELIVERY FOLLOW PASS rows=1024"]
        for role in paths:
            cmd += ["--expect",role+":checkpoint history: battleTick="+str(history+1)+" boundaryBattleTick="+str(history+30)]
            if phase=="import" and a.companion_attack:cmd += ["--expect",role+":checkpoint companion attack: actor=2 source action="+str(companion_action)+" recipient action=11"]
            import_path=out/"container-only-no-sidecar" if a.combined else paths["host"]
            setting = ("BT3_CHECKPOINT_DISC_BUILD_OUT="+str(paths[role]) if phase=="export" else "BT3_CHECKPOINT_DISC_BUILD_IN="+str(import_path))
            cmd += ["--client-env", role+":"+setting]
            if a.live_tail:
                if phase=="export":
                    for suffix in (".live.boundary",".live.boundary.part",".inputs",".inputs.part"):(out/(role+suffix)).unlink(missing_ok=True)
                    cmd += ["--client-env",role+":BT3_CHECKPOINT_CAPTURE_OUT="+str(out/(role+".live.boundary")),"--client-env",role+":BT3_CHECKPOINT_TAIL_OUT="+str(out/(role+".inputs")),"--client-env",role+":BT3_CHECKPOINT_TAIL_COUNT=256","--client-env",role+":BT3_CHECKPOINT_TAIL_TEST_INPUT=1",
                            "--expect",role+":checkpoint live snapshot: PUBLISHED", "--expect",role+":checkpoint input tail: PUBLISHED count=256", "--expect",role+":checkpoint input tail: SOURCE ADVANCED AFTER PUBLICATION"]
                else:
                    if a.apply_feed:
                        if a.concurrent:serial=1
                        else:
                            packet=(out/"guest.feed").read_bytes();serial=struct.unpack_from("<Q",packet,4+40)[0]
                        cmd += ["--client-env",role+":BT3_CHECKPOINT_APPLY_FEED=1","--client-env",role+":BT3_CHECKPOINT_REPLAY_FEED="+str(out/"guest.feed"),"--client-env",role+":BT3_CHECKPOINT_REPLAY_SERIAL="+str(serial),"--expect",role+":checkpoint native feed: APPLY PASS through_delta=1140","--reject",role+":checkpoint native feed: REJECT"]
                    input_tail=out/("wire.inputs" if a.wire_delivery else "host.inputs")
                    if a.concurrent:
                        epoch,boundary=1,None
                        cmd += ["--client-env",role+":BT3_CHECKPOINT_CONCURRENT_REPLAY=1","--client-env",role+":BT3_CHECKPOINT_LIVE_IN="+str(out/"source.live"),"--client-env",role+":BT3_CHECKPOINT_RUN_NONCE="+run_nonce,"--client-env",role+":BT3_CHECKPOINT_CONCURRENT_RELEASE="+str(out/"receiver.release"),"--expect",role+":checkpoint concurrent: PREWARM WAIT","--expect",role+":checkpoint concurrent: ENDPOINT HOLD","--reject",role+":checkpoint concurrent: REJECT"]
                    else:
                        tail=input_tail.read_bytes();epoch,boundary=struct.unpack_from("<QQ",tail,32)
                    cmd += ["--client-env",role+":BT3_CHECKPOINT_TAIL_IN="+str(input_tail),"--client-env",role+":BT3_CHECKPOINT_TAIL_EPOCH="+str(epoch),"--client-env",role+":BT3_CHECKPOINT_TAIL_REQUIRE_GAMEPLAY_DIFF=1",
                            "--expect",role+":checkpoint input tail: REPLAY BOUND", "--expect",role+":checkpoint input tail: REPLAY PASS"]
                    if boundary is not None:cmd += ["--client-env",role+":BT3_CHECKPOINT_TAIL_BOUNDARY="+str(boundary)]
            if a.continue_until>120 or a.boundary_only:
                tail=out/(phase+"-"+role+".tail");tail.unlink(missing_ok=True)
                cmd += ["--client-env",role+":BT3_CHECKPOINT_CONTINUATION_OUT="+str(tail),"--expect",role+":checkpoint continuation: CAPTURE PASS through="+str(a.continue_until)]
            if a.battle_archive:cmd += ["--expect",role+":checkpoint control: "+phase.upper()+" PASS","--expect",role+":checkpoint control audit: tick=120"]
            if a.charge_graph:
                graph_path=pathlib.Path(str(paths[role] if phase=="export" else import_path if a.battle_archive else paths["host"])+".chargegraph")
                cmd += ["--client-env",role+":BT3_CHECKPOINT_CHARGE_GRAPH_"+("OUT=" if phase=="export" else "IN=")+str(graph_path),"--expect",role+":checkpoint charge graph: "+phase.upper()+" PASS"]
            if a.effect_audit:
                audit_path=out/(phase+"-"+role+".effects.jsonl")
                audit_path.unlink(missing_ok=True)
                cmd += ["--client-env",role+":BT3_CHECKPOINT_EFFECT_AUDIT="+str(audit_path),"--expect",role+":checkpoint effects audit: tick=30 phase=0"]
            if a.emitter_resources:
                resource_path=pathlib.Path(str(paths[role] if phase=="export" else import_path if a.battle_archive else paths["host"])+".emitres")
                cmd += ["--client-env",role+":BT3_CHECKPOINT_EMITTER_RES_"+("OUT=" if phase=="export" else "IN=")+str(resource_path),"--expect",role+":checkpoint emitter resources: "+phase.upper()+" PASS"]
            if a.emitter_bundle:
                bundle_path=pathlib.Path(str(paths[role] if phase=="export" else import_path if a.battle_archive else paths["host"])+".emitbundle")
                cmd += ["--client-env",role+":BT3_CHECKPOINT_EMITTER_BUNDLE_"+("OUT=" if phase=="export" else "IN=")+str(bundle_path),"--expect",role+":checkpoint emitter bundle: "+phase.upper()+" PASS"]
            if phase=="import" and a.emitter_live:
                cmd += ["--expect",role+":checkpoint emitter live pool: PASS"]
            if phase=="import" and a.combined:
                assert not import_path.exists() and not pathlib.Path(str(import_path)+".roster").exists()
                archive=out/("wire.boundary" if a.wire_delivery else "host.live.boundary" if a.live_tail else "host.boundary" if a.boundary_only else "host.battle" if a.battle_archive else "host.combined")
                if a.battle_archive:
                    assert all(not pathlib.Path(str(import_path)+suffix).exists() for suffix in ("", ".aura", ".rigid", ".objects", ".roster", ".emitres", ".emitbundle", ".chargegraph", ".control"))
                    cmd += ["--client-env",role+":BT3_CHECKPOINT_BATTLE_ARCHIVE=1"]
                    if a.battle_undo:
                        cmd += ["--client-env",role+":BT3_CHECKPOINT_BATTLE_UNDO="+str(a.battle_undo),"--expect",role+":checkpoint undo: ROLLBACK PASS","--expect",role+":checkpoint undo: COMMIT PASS"]
                cmd += ["--client-env",role+":BT3_CHECKPOINT_COMBINED_IN="+str(archive),"--expect",role+":checkpoint combined: "+("all nine schemas and cross-section bindings preflighted" if a.battle_archive else "all five trace schemas and records preflighted")]
            if phase=="import" and a.boundary_only:cmd += ["--expect",role+":checkpoint boundary: imported bytes="]
            if a.rng_trace:
                cmd += ["--client-env",role+":BT3_CHECKPOINT_DISC_RNG_TRACE="+str(out/(phase+"-"+role+".rng.txt"))]
            if a.view:
                cmd += ["--expect",role+":checkpoint camera: selected mode="+str({"game":0,"free":1,"overview":3}[a.view])]
            if a.aura_restore:
                cmd += ["--expect",role+":checkpoint aura: "+("IMPORT OBSERVED" if phase=="import" and a.boundary_only else phase.upper())+" PASS snapshots=9", "--expect",role+":checkpoint glow: "+("IMPORT OBSERVED" if phase=="import" and a.boundary_only else phase.upper())+" PASS snapshots=9"]
            if a.stage_rigid:
                cmd += ["--expect",role+":checkpoint rigid: "+("IMPORT OBSERVED" if phase=="import" and a.boundary_only else phase.upper())+" PASS snapshots=10"]
            if a.stage_objects:
                cmd += ["--expect",role+":checkpoint stage objects: "+("IMPORT OBSERVED" if phase=="import" and a.boundary_only else phase.upper())+" PASS snapshots=10"]
                if a.stage_objects=="falling":
                    cmd += ["--expect",role+":checkpoint stage objects: natural cleanup PASS"]
            if a.roster:
                cmd += ["--expect",role+":checkpoint roster: "+("IMPORT OBSERVED" if phase=="import" and a.boundary_only else phase.upper())+" PASS snapshots=10 finalTick=120"]
                if phase=="import":cmd += ["--expect",role+":checkpoint ground: recipient history differs in ","--expect",role+":checkpoint volumes: importing active attack geometry;","--expect",role+(":checkpoint late RNG: OBSERVED tick=120" if a.boundary_only else ":checkpoint late RNG: IMPORT PASS tick=120")]
            if phase=="import" and a.source_attack:cmd += ["--expect",role+":checkpoint source attack: source action="+str(175 if a.source_ki_charge else 112)+" recipient action=11"]
            if phase=="import" and a.attack_history:cmd += ["--expect",role+":checkpoint attack history: source action="]
            if phase=="export":
                cmd += ["--client-env", role+":BT3_CHECKPOINT_DISC_BUILD_COUNT="+str(count)]
            if a.particle_pool:
                cmd += ["--expect",role+":checkpoint particle pool: PASS"]
            if a.emitter_runtime and phase=="export":
                cmd += ["--expect",role+":checkpoint emitter runtime: PASS"]
            if a.emitter_ctor and phase=="export":
                cmd += ["--expect",role+":checkpoint emitter constructor: PASS"]
            if a.fault and count and phase=="import":
                cmd += ["--expect", role+":checkpoint disc build rollback: PASS; shots="+str(count)]
            cmd += ["--expect", role+":checkpoint disc build: "+("IMPORT OBSERVED" if phase=="import" and a.boundary_only else phase.upper())+" PASS; shots="+str(count)+" snapshots=9",
                    "--expect", role+":checkpoint disc build cleanup: PASS; shots="+str(count)]
        if a.whole_live:
            fresh=out/'fresh-host.boundary'
            for suffix in ('','.part','.meta','.inputs','.inputs.part'):pathlib.Path(str(fresh)+suffix).unlink(missing_ok=True)
            cmd += ['--env','BT3_CHECKPOINT_WHOLE_LIVE_TEST=1','--client-env','host:BT3_CHECKPOINT_WHOLE_OUT='+str(fresh),
                    '--client-env','host:BT3_CHECKPOINT_FRESH_TAIL=1','--expect','host:checkpoint whole transfer: PASS role=sender',
                    '--expect','host:checkpoint fresh: FILE CONFIRMED'+('' if a.natural_producer else ' tick=87'),'--expect','host:checkpoint fresh tail: FILE CONFIRMED',
                    '--reject','host:checkpoint fresh tail: REJECT']
        elif a.fresh_capture_tick:
            assert a.observer_follow and 31<=a.fresh_capture_tick<=a.continue_until and (a.fresh_capture_tick<=90 or a.fresh_capture_tick%30==0 or a.fresh_capture_tick==a.continue_until)
            for source_role in ('host','guest'):
                fresh=out/('fresh-'+source_role+'.boundary')
                for suffix in ('','.part','.meta','.inputs','.inputs.part'):pathlib.Path(str(fresh)+suffix).unlink(missing_ok=True)
                if a.fresh_capture_tail:
                    assert not a.fresh_capture_reject
                    cmd += ['--client-env',source_role+':BT3_CHECKPOINT_FRESH_TAIL=1','--expect',source_role+':checkpoint fresh tail: FILE CONFIRMED','--reject',source_role+':checkpoint fresh tail: REJECT']
                if a.fresh_capture_cancel:
                    assert a.fresh_capture_reject
                    cmd += ['--client-env',source_role+':BT3_CHECKPOINT_FRESH_CANCEL_TEST=1']
                cmd += ['--client-env',source_role+':BT3_CHECKPOINT_FRESH_OUT='+str(fresh),
                        '--client-env',source_role+':BT3_CHECKPOINT_FRESH_TICK='+str(a.fresh_capture_tick),
                        '--expect',source_role+(':checkpoint fresh: REJECT tick=' if a.fresh_capture_reject else ':checkpoint fresh: FILE CONFIRMED tick=')+str(a.fresh_capture_tick)]
        if a.capture_interval:
            assert a.fresh_capture_tick==60 and a.fresh_capture_tail and bool(a.fresh_publish)==bool(a.fresh_apply)
            for k,v in enumerate(cmd):
                if v in ('host:checkpoint fresh: FILE CONFIRMED tick=60','guest:checkpoint fresh: FILE CONFIRMED tick=60'):
                    cmd[k]=v.replace('FILE CONFIRMED','REJECT')
            for role in ('host','guest'):cmd += ['--client-env',role+':BT3_CHECKPOINT_FRESH_INTERVAL='+str(a.capture_interval)]
            cmd += ['--client-env','host:BT3_CHECKPOINT_FRESH_PUBLISH=1']
        if a.observer_bootstrap:
            assert a.boundary_only and a.live_tail and a.wire_delivery and a.moving_feed and not a.concurrent and a.history_frames==617 and (a.continue_until in (900,1200,1800,2400,3000,3600) if a.observer_follow else a.continue_until==600)
            cmd += ['--checkpoint-watch','--spectators','1','--paced','--client-env','host:BT3_CHECKPOINT_OBSERVER_HOST=1',
                    '--client-env','watch0:BT3_CHECKPOINT_OBSERVER=1','--client-env','watch0:BT3_CHECKPOINT_OBSERVER_PERMISSION_TEST=1',
                    '--expect','host:checkpoint observer: ACCEPT role=10 mask=3','--expect','host:checkpoint observer: DETACHED mask=3',
                    '--expect','watch0:checkpoint observer: PREFETCH PASS rows=1024 mask=3 frame=0']
            for k,v in enumerate(cmd):
                if v.startswith('guest:BT3_CHECKPOINT_WIRE_RECEIVE=') or v.startswith('guest:BT3_CHECKPOINT_FEED_') or v.startswith('guest:checkpoint wire:') or v.startswith('guest:checkpoint feed:'):
                    cmd[k]='watch0:'+v.split(':',1)[1]
                if cmd[k].startswith('watch0:BT3_CHECKPOINT_FEED_DELAY_FRAMES='):cmd[k]='watch0:BT3_CHECKPOINT_FEED_DELAY_FRAMES=0'
            if a.observer_apply:
                assert not a.observer_bootstrap_reject and not (root/'@tcp').exists()
                cmd.remove('--paced')
                for k,v in enumerate(cmd):
                    if v=='watch0:checkpoint observer: PREFETCH PASS rows=1024 mask=3 frame=0':cmd[k]='watch0:checkpoint observer: APPLY VERIFIED through_delta=1140'
                cmd += ['--checkpoint-watch-apply','--client-env','host:BT3_PACED=1','--client-env','guest:BT3_PACED=1',
                        '--client-env','host:BT3_CHECKPOINT_LIVE_OUT='+str(out/'source.live'),'--client-env','host:BT3_CHECKPOINT_RUN_NONCE='+run_nonce]
                for key,value in dict(BT3_CHECKPOINT_OBSERVER_APPLY='1',BT3_CHECKPOINT_APPLY_FEED='1',BT3_CHECKPOINT_HISTORY_FRAMES='0',
                                      BT3_CHECKPOINT_DISC_BUILD_IN='@tcp',BT3_CHECKPOINT_COMBINED_IN='@tcp',BT3_CHECKPOINT_TAIL_IN='@tcp',
                                      BT3_CHECKPOINT_EMITTER_RES_IN='@tcp',BT3_CHECKPOINT_EMITTER_BUNDLE_IN='@tcp',BT3_CHECKPOINT_CHARGE_GRAPH_IN='@tcp',
                                      BT3_CHECKPOINT_BATTLE_ARCHIVE='1',BT3_CHECKPOINT_BATTLE_UNDO=str(a.observer_restore_fault),
                                      BT3_CHECKPOINT_CONTINUATION_OUT=str(out/'observer.tail'),BT3_CHECKPOINT_EFFECT_AUDIT=str(out/'observer.effects.jsonl'),
                                      BT3_CHECKPOINT_OBSERVER_RELEASE=str(out/'observer.release')).items():cmd += ['--client-env','watch0:'+key+'='+value]
                if a.observer_follow:
                    cmd += ['--checkpoint-watch-follow','--client-env','watch0:BT3_CHECKPOINT_OBSERVER_FOLLOW=1']
                    for k,v in enumerate(cmd):
                        if v=='watch0:checkpoint feed: DELIVERY FOLLOW PASS rows=1024':cmd[k]='watch0:checkpoint observer: FOLLOW PROGRESS'
                        if v=='watch0:checkpoint observer: APPLY VERIFIED through_delta=1140':cmd[k]='watch0:checkpoint observer: APPLY VERIFIED through_delta='+str(2*(a.continue_until-30))
                if a.observer_expire:
                    assert a.observer_follow and a.observer_interrupt>=11
                    filtered=[];k=0
                    while k<len(cmd):
                        if cmd[k] in ('--expect','--reject') and k+1<len(cmd) and cmd[k+1].startswith('watch0:') and ('checkpoint feed:' in cmd[k+1] or 'checkpoint observer: APPLY VERIFIED' in cmd[k+1] or 'checkpoint observer: FOLLOW PROGRESS' in cmd[k+1]):k+=2;continue
                        filtered.append(cmd[k]);k+=1
                    cmd=filtered+['--checkpoint-watch-expire','--expect','watch0:checkpoint observer: REFRESH REQUIRED']
                if a.generation_rotate:
                    cmd += ['--client-env','host:BT3_CHECKPOINT_GENERATION_ROTATE_TEST=1',
                            '--expect','host:checkpoint generation: ROTATED latest=2 pinned=1',
                            '--expect','host:checkpoint generation: FEED PIN PASS latest=2 connection=1',
                            '--expect','host:latest_tail=128 pinned_tail=256']
                cmd += ['--finish-file',str(out/'observer.finish')]
            if a.observer_bootstrap_reject:
                filtered=[];k=0
                while k<len(cmd):
                    if cmd[k] in ('--client-env','--expect') and k+1<len(cmd) and (cmd[k+1].startswith('host:BT3_CHECKPOINT_OBSERVER_HOST=') or 'checkpoint observer:' in cmd[k+1] or 'checkpoint wire:' in cmd[k+1] or 'checkpoint feed:' in cmd[k+1]):k+=2;continue
                    filtered.append(cmd[k]);k+=1
                cmd=filtered+['--checkpoint-watch-reject','--expect','watch0:Experimental checkpoint observer is unavailable.']
        if a.fresh_publish:
            cmd += ['--client-env','host:BT3_CHECKPOINT_FRESH_PUBLISH=1']
            if a.fresh_publish_reject:
                cmd += ['--client-env','host:BT3_CHECKPOINT_FRESH_PUBLISH_BAD_HASH_TEST=1',
                        '--expect','host:checkpoint fresh wire: REJECT','--reject','host:checkpoint fresh wire: PUBLISHED']
            else:
                cmd[cmd.index('--spectators')+1]='2'
                cmd += ['--checkpoint-fresh-watch','--expect','host:checkpoint fresh wire: PUBLISHED serial=2 ',
                        '--expect','host:checkpoint generation: FEED PIN PASS latest=2 connection=1',
                        '--reject','host:checkpoint fresh wire: REJECT',
                        '--client-env','host:BT3_CHECKPOINT_FRESH_FEED_AUDIT='+str(out/'fresh-sent.feed')]
                for suffix in ('.boundary','.inputs'):(out/('fresh-wire'+suffix)).unlink(missing_ok=True)
                for name in ('fresh-sent.feed','fresh-received.feed'):(out/name).unlink(missing_ok=True)
                for key,value in dict(BT3_CHECKPOINT_OBSERVER='1',BT3_CHECKPOINT_WIRE_RECEIVE=str(out/'fresh-wire'),
                                      BT3_CHECKPOINT_FEED_RECEIVE=str(out/'fresh-received.feed'),BT3_CHECKPOINT_FEED_COUNT='1024',BT3_CHECKPOINT_FEED_DELAY_FRAMES='0').items():
                    cmd += ['--client-env','watch1:'+key+'='+value]
        if a.fresh_apply:
            cmd += ['--checkpoint-fresh-apply',str(600 if a.mid_refresh else 300 if a.auto_refresh else 510 if a.capture_interval else a.fresh_capture_tick),'--client-env','watch1:BT3_CHECKPOINT_LATER_RESTORE=1']
            if a.capture_interval:cmd += ['--checkpoint-fresh-wait-serial','4']
            if a.late_entry_generation:cmd += ['--checkpoint-fresh-wait-serial',str(a.late_entry_generation),'--env','BT3_CHECKPOINT_WIRE_CLOCK_TEST=1']
            for k in range(len(cmd)-1):
                if cmd[k]=='--client-env' and cmd[k+1].startswith('watch0:') and not cmd[k+1].startswith('watch0:BT3_CHECKPOINT_OBSERVER_PERMISSION_TEST='):
                    keyvalue=cmd[k+1].split(':',1)[1]
                    key,value=keyvalue.split('=',1)
                    if key in ('BT3_CHECKPOINT_WIRE_RECEIVE','BT3_CHECKPOINT_FEED_RECEIVE'):continue
                    if a.whole_live and key in ('BT3_CHECKPOINT_DISC_BUILD_IN','BT3_CHECKPOINT_COMBINED_IN','BT3_CHECKPOINT_BATTLE_UNDO','BT3_CHECKPOINT_OBSERVER_RESTORE_FAULT'):continue
                    if key=='BT3_CHECKPOINT_CONTINUATION_OUT':value=str(out/'fresh-observer.tail')
                    if key=='BT3_CHECKPOINT_EFFECT_AUDIT':value=str(out/'fresh-observer.effects.jsonl')
                    if key=='BT3_CHECKPOINT_OBSERVER_RELEASE':value=str(out/'fresh-observer.release')
                    cmd += ['--client-env','watch1:'+key+'='+value]
            # The loop above iterates its original range; added settings only
            # configure the second native observer, never replace its wire input.
        if a.whole_live and a.fresh_apply:
            settings=dict(BT3_CHECKPOINT_WHOLE_FRESH_IN='@tcp',BT3_CHECKPOINT_WHOLE_SOURCE_TICK='0' if a.late_entry_generation else '87',BT3_CHECKPOINT_DISC_BUILD_COUNT='0',BT3_CHECKPOINT_BATTLE_PLAN_TEST='1',BT3_CHECKPOINT_WHOLE_APPLY_TEST='1',BT3_CHECKPOINT_COMBINED_IMPACT_RESTORE_TEST='1')
            for key,value in settings.items():cmd += ['--client-env','watch1:'+key+'='+value]
            cmd += ['--expect','watch1:checkpoint whole fresh load: PASS','--expect','watch1:checkpoint whole fresh bind: PASS','--expect','watch1:checkpoint whole retained: PASS','--expect','watch1:checkpoint whole native roundtrip: PASS stage=8 fault=8',
                    '--reject','watch1:checkpoint whole native roundtrip: FAIL','--reject','watch1:checkpoint whole fresh load: FAIL','--reject','watch1:checkpoint whole retained: FAIL']
        if a.self_prepare_resources:cmd += ['--client-env','watch1:BT3_CHECKPOINT_SELF_PREPARE_TEST=1','--expect','watch1:checkpoint receiver resources: READY','--expect','watch1:checkpoint receiver resources RNG: PASS','--reject','watch1:checkpoint receiver resources RNG: FAIL']
        if a.natural_producer:
            for role in ('host','guest'):cmd += ['--client-env',role+':BT3_CHECKPOINT_NATURAL_PRODUCER_TEST=1','--expect',role+':checkpoint natural producer: SPAWN']
        if a.minimal_scene:cmd += ['--client-env','watch1:BT3_CHECKPOINT_MINIMAL_SCENE_TEST=1','--expect','watch1:checkpoint minimal scene: READY']
        if a.auto_verify:
            for role in ('host','guest','watch1'):cmd += ['--client-env',role+':BT3_CHECKPOINT_AUTO_VERIFY=1']
            cmd += ['--expect','watch1:checkpoint observer: AUTO VERIFIED','--expect','host:checkpoint verify: ACCEPT','--reject','watch1:checkpoint observer: AUTO VERIFY REJECT']
        if a.auto_refresh:
            for role in ('host','watch1'):cmd += ['--client-env',role+':BT3_CHECKPOINT_WHOLE_REFRESH_TEST=1']
            cmd += ['--client-env','watch1:BT3_CHECKPOINT_REFRESH_HOLD_MS='+str(a.refresh_hold_ms),'--expect','host:checkpoint refresh: SEND serial=3','--expect','watch1:checkpoint refresh: RECEIVER RESET old_serial=2','--expect','watch1:checkpoint refresh: PREAPPLY READY serial=3','--reject','watch1:checkpoint refresh: REJECT']
        if a.mid_reapply and (not a.late_entry_generation or a.repeat_recovery):cmd += ['--client-env','watch1:BT3_CHECKPOINT_MID_REAPPLY_TEST=1','--expect','watch1:checkpoint mid reapply: PREPARED','--expect','watch1:checkpoint mid reapply: PASS','--expect','watch1:checkpoint mid binding undo: PASS','--reject','watch1:checkpoint mid binding undo: FAIL','--reject','watch1:checkpoint mid reapply: FAIL']
        if a.mid_refresh and (not a.late_entry_generation or a.repeat_recovery):
            for role in ('host','watch1'):
                for key in ('BT3_CHECKPOINT_MID_REFRESH_TEST','BT3_CHECKPOINT_WHOLE_REFRESH_TEST'):cmd += ['--client-env',role+':'+key+'=1']
            cmd += ['--expect','host:checkpoint refresh: EXPIRED','--expect','watch1:checkpoint mid refresh: STAGED','--reject','watch1:checkpoint mid refresh: FAIL']
        if a.periodic_capture:cmd += ['--checkpoint-dynamic-source','--client-env','host:BT3_CHECKPOINT_PERIODIC_CAPTURE_TEST=1','--client-env','host:BT3_CHECKPOINT_PERIODIC_INTERVAL=512','--client-env','host:BT3_CHECKPOINT_PERIODIC_LIMIT='+('1' if a.capture_blocker else '4' if a.repeat_recovery and a.continue_until==1800 else '3' if a.repeat_recovery else '2'),'--expect','host:checkpoint periodic: ATTEMPT']
        if a.stream_recovery:cmd += ['--client-env','watch0:BT3_CHECKPOINT_AUTO_VERIFY=1','--expect','watch0:checkpoint observer: AUTO VERIFIED','--env','BT3_CHECKPOINT_STREAM_RECOVERY_TEST=1']
        if a.stream_recovery and a.repeat_recovery:cmd += ['--expect','watch1:checkpoint repeated recovery: PASS ordinal=3','--expect','watch1:checkpoint recovery budget: RESET ordinal=3']
        if a.late_entry_generation:
            for role in ('host','watch1'):cmd += ['--client-env',role+':BT3_CHECKPOINT_WHOLE_REFRESH_TEST=1']
            cmd += ['--expect','watch1:checkpoint wire clock: PASS']
            if not a.repeat_recovery:cmd += ['--reject','watch1:checkpoint mid reapply:']
        if a.repeat_recovery and a.continue_until in (1800,2400,3000,3600):cmd += ['--env','BT3_CHECKPOINT_LONG_RECOVERY_TEST=1']
        if a.repeat_recovery:cmd += ['--client-env','host:BT3_CHECKPOINT_REPEAT_RECOVERY_TEST=1','--client-env','watch1:BT3_CHECKPOINT_REPEAT_RECOVERY_TEST=1','--expect','watch1:checkpoint repeated recovery: PASS ordinal=2','--reject','watch1:checkpoint repeated recovery: FAIL']
        if a.capture_blocker:cmd += ['--env','BT3_CHECKPOINT_CAPTURE_BLOCKER_TEST=1','--expect','host:checkpoint capture blocker: PASS','--expect','guest:checkpoint capture blocker: PASS','--expect','host:checkpoint periodic refusal: PASS','--expect','host:checkpoint global eligibility: REJECT','--reject','host:checkpoint periodic refusal: FAIL']
        if a.pressure_refresh and (not a.late_entry_generation or a.repeat_recovery):cmd += ['--client-env','watch1:BT3_CHECKPOINT_PRESSURE_REFRESH_TEST=1','--expect','watch1:checkpoint pressure: HOLD','--expect','watch1:checkpoint whole render queue: PASS']
        if a.auto_verify_bad:cmd += ['--client-env','watch1:BT3_CHECKPOINT_VERIFY_BAD_HASH_TEST=1']
        if a.observer_follow:cmd += ['--checkpoint-verify-end',str(a.continue_until)]
        if a.later_battle_undo:
            assert a.fresh_apply
            cmd += ['--client-env','watch1:BT3_CHECKPOINT_BATTLE_UNDO='+str(a.later_battle_undo),
                    '--expect','watch1:checkpoint undo: ROLLBACK PASS','--expect','watch1:checkpoint undo: COMMIT PASS']
        if a.concurrent and phase=="export":
            concurrent_source=subprocess.Popen(cmd,cwd=root);continue
        if a.concurrent:
            from tag_checkpoint_concurrent import run_overlap
            result=run_overlap(concurrent_source,cmd,root,out,label,a.continue_until,run_nonce)
            validate_export(paths,out,count,label)
        elif a.observer_apply:
            from tag_checkpoint_observer import run_observer
            result=run_observer(cmd,root,out,label,a.continue_until,run_nonce,a.observer_interrupt,a.observer_expire,(600 if a.mid_refresh else 300 if a.auto_refresh else 510 if a.capture_interval else a.fresh_capture_tick) if a.fresh_apply else 0)
        else:result=subprocess.run(cmd,cwd=root)
        if result.returncode:
            if phase=="import" and a.capture_divergence:
                for role in paths:
                    log=root/"port/build/tag-online"/(label+"-"+phase)/("bt4-"+role+".log")
                    assert "checkpoint disc build: FAIL step=" in log.read_text(errors="replace"),log
                    if a.rng_trace:assert (out/(phase+"-"+role+".rng.txt")).is_file()
                    if a.particle_pool:assert "checkpoint particle pool: PASS" in log.read_text(errors="replace")
                    if a.emitter_resources:assert "checkpoint emitter resources: IMPORT PASS" in log.read_text(errors="replace")
                    if a.emitter_bundle:assert "checkpoint emitter bundle: IMPORT PASS" in log.read_text(errors="replace")
                    if a.emitter_live:assert "checkpoint emitter live pool: PASS" in log.read_text(errors="replace")
                print("REPRODUCED checkpoint divergence; trace retained; this is NOT a passing restore",flush=True)
                sys.exit(2)
            result.check_returncode()
        if a.lag and not (a.concurrent and phase=="import"):
            for role in paths:
                log = root/"port/build/tag-online"/(label+"-"+phase)/("bt4-"+role+".log")
                assert max(map(int,re.findall(r"rollbacks (\d+)",log.read_text(errors="replace"))),default=0)>0,log
        if a.particle_pool and a.source_ki_charge and phase=="export":
            for role in paths:
                log=root/"port/build/tag-online"/(label+"-"+phase)/("bt4-"+role+".log")
                particle_counts=re.findall(r"checkpoint particle pool: PASS emitters=(\d+) particles=(\d+)",log.read_text(errors="replace"))
                assert particle_counts and all(int(e)>0 and int(p)>0 for e,p in particle_counts),"Charged source must exercise a nonempty real particle pool"
        if phase=="export":validate_export(paths,out,count,label)


    if a.observer_bootstrap:
        from tag_checkpoint_continuation import compare_streams
        report=compare_streams(out/'export-host.tail',out/'export-guest.tail',a.continue_until,out/'bootstrap-source-comparison.json')
        assert report['match'],report
        if a.whole_live and a.fresh_publish_reject:
            log=(root/'port/build/tag-online'/(label+'-export')/'bt4-host.log').read_text(errors='replace')
            assert 'checkpoint fresh wire: REJECT' in log and 'checkpoint fresh wire: PUBLISHED' not in log
            observer=json.loads((out/'observer-verification.json').read_text());assert observer['matched']
            (out/'whole-live-rejected.json').write_text(json.dumps(dict(passed=True,prior_generation_retained=True,source_continued=True,observer=observer),indent=2)+'\n')
            print('PASS malformed whole candidate rejected; original players and observer continued unchanged',flush=True)
        elif a.whole_live:
            observer=json.loads((out/'observer-verification.json').read_text())
            source=out/('source-generation-'+str(observer['selected_generation'])+'.boundary') if a.repeat_recovery or a.late_entry_generation else out/'fresh-host.boundary'
            packet=source.read_bytes();wire=(out/'fresh-wire.boundary').read_bytes()
            assert packet==wire and packet[:8]==b'TCBP0001'
            inputs=source.with_suffix('.inputs') if a.repeat_recovery or a.late_entry_generation else out/'fresh-host.boundary.inputs'
            assert inputs.read_bytes()==(out/'fresh-wire.inputs').read_bytes()
            meta=(source.with_suffix('.meta') if a.repeat_recovery or a.late_entry_generation else out/'fresh-host.boundary.meta').read_text();source_tick=int(re.search(r'tick=(\d+)',meta)[1])
            if not a.periodic_capture:assert source_tick==(600 if a.mid_refresh else 300 if a.auto_refresh else 87)
            frame=struct.unpack_from('<I',packet,32)[0]
            observer=json.loads((out/'observer-verification.json').read_text());assert observer['matched'] and observer['later_receiver_matched']
            transfer=dict(passed=True,source_frame=frame,source_tick=source_tick,packet_bytes=len(packet),through=a.continue_until,observer=observer,scope='Same-host real room TCP; confirmed whole checkpoint into fresh read-only spectator; active-player admission and arbitrary combat not proven')
            if a.auto_refresh:
                from tag_checkpoint_refresh_verify import verify
                transfer['refresh']=verify(out)
            if a.mid_reapply and not a.mid_refresh and not a.late_entry_generation:
                from tag_checkpoint_reapply_verify import verify as verify_reapply
                transfer['reapply']=verify_reapply(out)
            if a.repeat_recovery:
                from tag_checkpoint_repeated_verify import verify as verify_repeated
                transfer['repeated_recovery']=verify_repeated(out)
            if a.late_entry_generation:
                from tag_checkpoint_late_entry_verify import verify as verify_entry
                transfer['entry']=verify_entry(out,a.late_entry_generation,repeated=a.repeat_recovery,natural=a.natural_producer)
            elif a.mid_refresh and not a.repeat_recovery:
                from tag_checkpoint_mid_refresh_verify import verify as verify_mid
                transfer['mid_refresh']=verify_mid(out)
            if a.self_prepare_resources:
                from tag_checkpoint_receiver_resources_verify import verify as verify_resources
                transfer['resources']=verify_resources(out)
            if a.minimal_scene:
                from tag_checkpoint_minimal_scene_verify import verify as verify_scene
                transfer['minimal_scene']=verify_scene(out)
            if a.natural_producer:
                from tag_checkpoint_natural_producer_verify import verify as verify_producer
                transfer['natural_producer']=verify_producer(out,a.fighters)
            if a.periodic_capture:
                from tag_checkpoint_periodic_verify import verify as verify_periodic
                transfer['periodic']=verify_periodic(out,repeated=a.repeat_recovery,extended=a.continue_until in (1800,2400,3000,3600),streaming=a.stream_recovery,entry=bool(a.late_entry_generation),natural=a.natural_producer)
            (out/'whole-live-verification.json').write_text(json.dumps(transfer,indent=2)+'\n')
            print('PASS confirmed live whole checkpoint and fresh native spectator:',transfer,flush=True)
        elif a.fresh_capture_tick:
            if a.capture_interval:
                from tag_checkpoint_snapshot import parts
                from tag_checkpoint_input_tail import inspect as inspect_tail
                log=(root/'port/build/tag-online'/(label+'-export')/'bt4-host.log').read_text(errors='replace')
                publications=[tuple(map(int,m)) for m in re.findall(r'checkpoint fresh wire: PUBLISHED serial=(\d+) boundary=(\d+) tick=(\d+)',log)]
                assert len(publications)>=3 and all(a[0]+1==b[0] and a[1]<b[1] and a[2]<b[2] for a,b in zip(publications,publications[1:]))
                assert ('checkpoint eligibility: REJECT' in log or 'checkpoint global eligibility: REJECT' in log) and 'checkpoint fresh: REJECT tick=60' in log
                fresh=[(out/('fresh-'+role+'.boundary')).read_bytes() for role in ('host','guest')]
                assert fresh[0]==fresh[1] and int.from_bytes(fresh[0][44:48],'little')==810
                tails=[(out/('fresh-'+role+'.boundary.inputs')).read_bytes() for role in ('host','guest')]
                assert tails[0]==tails[1] and inspect_tail(tails[0],fresh[0])['count']==256
                from tag_checkpoint_continuation import read_stream
                raw=parts(fresh[0],b'TCBND001',9)
                _,observed=read_stream(out/'export-host.tail',a.continue_until);current=observed[810]
                assert raw[4]==current[1] and raw[8]==current[2] and raw[2]==current[3] and raw[3]==current[4]
                assert raw[1]==current[5][32:] and raw[0]==current[6][32:]+current[7]
                assert fresh[0]!=(out/'host.live.boundary').read_bytes()

                if a.fresh_apply:
                    wire=(out/'fresh-wire.boundary').read_bytes()
                    assert int.from_bytes(wire[44:48],'little')==510
                    assert inspect_tail((out/'fresh-wire.inputs').read_bytes(),wire)['count']==256
                    observer_log=(root/'port/build/tag-online'/(label+'-export')/'bt4-watch1.log').read_text(errors='replace')
                    assert ('source_tick='+str(510)) in observer_log and 'FOLLOW PROGRESS' in observer_log
                (out/'periodic-publications.json').write_text(json.dumps(dict(publications=publications,last_tick=810,initial_capture_rejected=True),indent=2)+'\n')
                print('PASS prepared periodic capture: rejected unsupported tick 60, published multiple newer generations, source snapshots/tails match; original observer stays pinned and synchronized',flush=True)
            elif a.fresh_capture_reject:
                for role in ('host','guest'):
                    assert not (out/('fresh-'+role+'.boundary')).exists() and not (out/('fresh-'+role+'.boundary.meta')).exists()
                print('PASS unsupported fresh-candidate rejection: no confirmed file, original source pair and existing observer still match; unsupported state remains unimplemented.',flush=True)
            else:
                from tag_checkpoint_snapshot import parts
                from tag_checkpoint_continuation import read_stream
                from tag_checkpoint_archive import checksum
                fresh=[(out/('fresh-'+role+'.boundary')).read_bytes() for role in ('host','guest')]
                assert fresh[0]==fresh[1],'Confirmed fresh candidates differ across original clients'
                raw=parts(fresh[0],b'TCBND001',9);_,observed=read_stream(out/'export-host.tail',a.continue_until);r=observed[a.fresh_capture_tick]
                assert raw[4]==r[1] and raw[8]==r[2] and raw[2]==r[3] and raw[3]==r[4]
                assert raw[1]==r[5][32:] and raw[0]==r[6][32:]+r[7],'Fresh core does not match current observations'
                if a.fresh_capture_tick==35:
                    assert raw[0][:8]==b'TCDM0001'
                    shots=struct.unpack_from('<I',raw[0],12)[0]
                    set_bytes=struct.unpack_from('<I',raw[0],8)[0]
                    pool=raw[0][set_bytes:]
                    assert shots==count,('Active-shot fixture became empty or incomplete',shots,count)
                    assert pool[:8]==b'TCTP0001' and struct.unpack_from('<I',pool,16)[0]==shots
                    assert struct.unpack_from('<'+'I'*shots,pool,32)==tuple(range(shots)), 'Shot traversal and pool IDs disagree'
                    print('PASS active-shot candidate: shots='+str(shots)+'; canonical pool traversal matches shot array',flush=True)
                initial=(out/'host.live.boundary').read_bytes();assert fresh[0]!=initial,'Fresh capture reused original bytes'
                old_boundary=struct.unpack_from('<Q',(out/'host.inputs').read_bytes(),40)[0]
                for role in ('host','guest'):
                    meta=(out/('fresh-'+role+'.boundary.meta')).read_text();values=dict(re.findall(r'(\w+)=([0-9a-f]+)',meta))
                    assert int(values['tick'])==a.fresh_capture_tick and int(values['frame'])==old_boundary+2*(a.fresh_capture_tick-30)
                    assert int(values['hash'],16)==checksum(fresh[0])
                if a.fresh_capture_tail:
                    from tag_checkpoint_input_tail import inspect as inspect_tail
                    tails=[(out/('fresh-'+role+'.boundary.inputs')).read_bytes() for role in ('host','guest')]
                    assert tails[0]==tails[1], 'New candidate input tails differ across source clients'
                    info=inspect_tail(tails[0],fresh[0]);assert info['count']==256
                    assert info['boundary']==int(values['frame']) and info['boundary']>old_boundary
                    original=(out/'host.inputs').read_bytes();old=inspect_tail(original,initial)
                    rows={old['first']+i:original[96+i*180:96+(i+1)*180] for i in range(old['count'])}
                    feed=(out/'host.feed').read_bytes();offset=0
                    while offset<len(feed):
                        length=struct.unpack_from('<I',feed,offset)[0];packet=feed[offset+4:offset+4+length];offset+=4+length
                        first=struct.unpack_from('<Q',packet,64)[0];count=struct.unpack_from('<I',packet,12)[0]
                        for i in range(count):rows[first+i]=packet[112+i*180:112+(i+1)*180]
                    for i in range(256):assert tails[0][96+i*180:96+(i+1)*180]==rows[info['first']+i], 'Fresh tail differs from actual original-generation confirmed inputs'
                    try:inspect_tail(tails[0],initial)
                    except ValueError:pass
                    else:raise AssertionError('New tail accepted the old snapshot context')
                    if a.fresh_publish and not a.fresh_publish_reject:
                        assert (out/'fresh-wire.boundary').read_bytes()==fresh[0]
                        assert (out/'fresh-wire.inputs').read_bytes()==tails[0]
                        from tag_checkpoint_feed import inspect_stream
                        sent=(out/'fresh-sent.feed').read_bytes();received=(out/'fresh-received.feed').read_bytes()
                        assert (sent.startswith(received) and len(sent)-len(received)<=2996) if a.fresh_apply else sent==received,'New observer feed differs from its connection-bound source feed'
                        delivered=inspect_stream(received,fresh[0],tails[0]);assert delivered['rows']>2080 if a.fresh_apply else delivered['rows']==1024
                        print('PASS later native TCP restoration and continuation; independent receiver/source comparison passed, no admission.' if a.fresh_apply else 'PASS genuinely later TCP delivery and 1024 input rows; original observer continues verified native replay. New observer is prefetch-only, not restored/admitted.',flush=True)
                    publication_scope='later receiver restored and independently compared' if a.fresh_apply else 'published and delivered; new receiver not restored' if a.fresh_publish and not a.fresh_publish_reject else 'publication rejected; prior generation retained' if a.fresh_publish_reject else 'not activated/restored'
                    print('PASS genuine later tail: 256 confirmed rows match original-generation inputs; new hash/boundary, source ring retained;',publication_scope,flush=True)
                print('PASS genuine new supported-state candidate:',len(fresh[0]),'bytes at tick',a.fresh_capture_tick,'; current core/extras preflighted;', 'later receiver restored and independently compared' if a.fresh_apply else 'receiver restoration not claimed',flush=True)
        if a.whole_transfer:
            from tag_checkpoint_whole_transfer import verify_transfer
            transfer=verify_transfer(out,root/'port/build/tag-online'/(label+'-export'),a.continue_until)
            print('PASS imported whole-plan retained in running guest:',transfer,flush=True)
        if a.effect_audit:
            from tag_checkpoint_effect_audits import compare_audits
            effects=compare_audits(out/'export-host.effects.jsonl',out/'export-guest.effects.jsonl',a.continue_until,out/'bootstrap-source-effects-comparison.json',start=31)
            assert effects['match'],effects
        log=(root/'port/build/tag-online'/(label+'-export')/'bt4-host.log').read_text(errors='replace')
        if a.observer_bootstrap_reject:
            assert 'checkpoint observer: ACCEPT' not in log
            print('PASS disabled source bootstrap rejected only the newcomer; original players continued 600 confirmed frames and matched gameplay.',flush=True)
            continue
        if a.observer_expire:
            assert 'checkpoint observer: DETACHED mask=3' in log
            print('PASS spectator-only expiry: old replay cache discarded, source producers continue and match; fresh snapshot delivery remains unimplemented.',flush=True)
            continue
        assert log.count('checkpoint observer: BLOCKED')==4
        assert all('role=10 mask=3' in line for line in log.splitlines() if 'checkpoint observer: BLOCKED' in line)
        if a.observer_apply:
            print(f'PASS native TCP follow: state matched through tick {a.continue_until}, simulation resumed for 600 more consumed input frames with <=600 cached rows; prepared stock fixture, no admission.' if a.observer_follow else 'PASS direct source-room native restore: held observer matches original clients after TCP-only checkpoint and confirmed-input replay; prepared stock fixture, no admission.',flush=True)
            continue
        print('PASS direct source-room bootstrap: native resource preload, checked TCP checkpoint and 1024 rolling inputs, no input seat; four forbidden commands rejected; clean detach; source gameplay matches. NOT simulation restore or spectator admission.',flush=True)
        continue
    if a.continue_until>120 or a.boundary_only:
        from tag_checkpoint_continuation import compare_streams
        pairs=[("export-host","export-guest"),("import-host","import-guest"),("export-host","import-host"),("export-guest","import-guest")]
        for left,right in pairs:
            result=compare_streams(out/(left+".tail"),out/(right+".tail"),a.continue_until,out/(left+"-vs-"+right+".continuation.json"))
            assert result["match"],result
        print("PASS exact supported continuation:",result["samples"],"samples through",a.continue_until,"seven canonical groups; both source/receiver roles",flush=True)
        if a.whole_transfer:
            from tag_checkpoint_whole_transfer import verify_transfer
            transfer=verify_transfer(out,root/'port/build/tag-online'/(label+'-export'),a.continue_until)
            print('PASS imported whole-plan retained in running guest:',transfer,flush=True)
        if a.effect_audit:
            from tag_checkpoint_effect_audits import compare_audits
            for left,right in pairs:
                audit=compare_audits(out/(left+".effects.jsonl"),out/(right+".effects.jsonl"),a.continue_until,out/(left+"-vs-"+right+".effects-comparison.json"),start=31 if a.boundary_only else 121)
                assert audit["match"],audit
            print("PASS exact effect inventories:",audit["samples"],"samples through",a.continue_until,"both source/receiver roles",flush=True)
    print("PASS description-driven fresh-process ordinary-shot restore:",count,"shots; receiver receives no count/constructor recipe outside checkpoint; fixed arena, not full battle restore",flush=True)
