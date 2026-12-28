"""Prepared single-room TCP restore; files coordinate only independent diagnostics."""
import json,re,subprocess,time,os
from tag_checkpoint_concurrent import read_live
from tag_checkpoint_continuation import read_stream,compare_observations as compare_states
from tag_checkpoint_effect_audits import read_audit,compare_observations as compare_effects

def pause_native(pid,seconds,runtime,out,nonce):
    import ctypes
    k=ctypes.windll.kernel32;n=ctypes.windll.ntdll
    k.OpenProcess.restype=ctypes.c_void_p
    handle=k.OpenProcess(0x0800,False,pid)
    assert handle,'Cannot open observer process for interruption fixture'
    before=read_live(out/'source.live',nonce);assert before
    try:
        assert n.NtSuspendProcess(ctypes.c_void_p(handle))==0
        try:
            until=time.monotonic()+seconds
            while time.monotonic()<until:
                assert runtime.poll() is None,'Runtime exited while observer suspended'
                time.sleep(.05)
            after=read_live(out/'source.live',nonce);assert after and after['head']>=before['head']+30,'Source did not advance during observer suspension'
        finally:assert n.NtResumeProcess(ctypes.c_void_p(handle))==0
    finally:k.CloseHandle(ctypes.c_void_p(handle))
    return dict(seconds=seconds,head_before=before['head'],head_after=after['head'],oldest_after=after['oldest'])

def archive_published(out,text,expected_rows=256):
    # Independent diagnostics only: no archived file is read by the game.
    import struct
    from tag_checkpoint_archive import checksum
    publications=[tuple(map(int,x)) for x in re.findall(r'checkpoint fresh wire: PUBLISHED serial=(\d+) boundary=(\d+) tick=(\d+)',text)]
    for serial,boundary,tick in publications:
        target=out/('source-generation-'+str(serial)+'.boundary')
        if target.exists():continue
        try:
            meta=(out/'fresh-host.boundary.meta').read_text();packet=(out/'fresh-host.boundary').read_bytes();tail=(out/'fresh-host.boundary.inputs').read_bytes()
            if not re.search(r'frame='+str(boundary)+r' tick='+str(tick)+r' ',meta):continue
            if packet[:8]!=b'TCBP0001' or struct.unpack_from('<I',packet,32)[0]!=boundary or tail[:8]!=b'TCLTAIL1' or struct.unpack_from('<Q',tail,40)[0]!=boundary:continue
            if len(tail)!=96+expected_rows*180 or struct.unpack_from('<Q',tail,48)[0]!=checksum(packet) or struct.unpack_from('<Q',tail,80)[0]!=checksum(tail[:80]+tail[88:]):continue
            target.with_suffix('.inputs').write_bytes(tail);target.with_suffix('.meta').write_text(meta);target.write_bytes(packet)
        except (OSError,ValueError,struct.error):continue

def run_observer(cmd,root,out,label,end,nonce,interrupt=0,expire=False,later=0):
    for name in ('observer.release','fresh-observer.release','observer.finish','source.live','source.live.part'):(out/name).unlink(missing_ok=True)
    natural='host:BT3_CHECKPOINT_NATURAL_PRODUCER_TEST=1' in cmd
    automatic='watch1:BT3_CHECKPOINT_AUTO_VERIFY=1' in cmd
    repeated='watch1:BT3_CHECKPOINT_REPEAT_RECOVERY_TEST=1' in cmd;windows=None
    late_entry='BT3_CHECKPOINT_WIRE_CLOCK_TEST=1' in cmd;streaming='BT3_CHECKPOINT_STREAM_RECOVERY_TEST=1' in cmd;target_recoveries=3 if streaming else 2
    if repeated or late_entry:
        for serial in range(2,64 if streaming else 7):
            for suffix in ('.boundary','.inputs','.meta'):(out/('source-generation-'+str(serial)+suffix)).unlink(missing_ok=True)
    runtime=subprocess.Popen(cmd,cwd=root);report=None;interruption=None
    # Native startup permits a cold BT4 content fingerprint per source client.
    # Start the strict restore deadline only after the source publishes live state.
    startup=int(cmd[cmd.index('--startup-timeout')+1]) if '--startup-timeout' in cmd else 600
    players=int(cmd[cmd.index('--players')+1]) if '--players' in cmd else 2
    deadline=time.monotonic()+startup*players+30;battle_started=False
    try:
        logs={r:root/'port/build/tag-online'/(label+'-export')/('bt4-'+r+'.log') for r in (('host','guest','watch0','watch1') if later else ('host','guest','watch0'))}
        while time.monotonic()<deadline:
            assert runtime.poll() is None,'Runtime exited before independent state verification'
            texts={r:p.read_text(errors='replace') if p.exists() else '' for r,p in logs.items()}
            if repeated or late_entry:archive_published(out,texts['host'])
            if interrupt and interruption is None and 'checkpoint effects audit: tick=300 phase=1' in texts['watch0']:
                pid=int((logs['watch0'].parent/'watch0.pid').read_text())
                interruption=pause_native(pid,interrupt,runtime,out,nonce)
                print('Observer native interruption; source stayed live:',interruption,flush=True)
                if expire:assert interruption['oldest_after']>interruption['head_before'],'Fixture did not expire all pre-pause history'
            if expire and 'checkpoint observer: REFRESH REQUIRED' in texts['watch0']:
                report=dict(expired=True,cache_discarded=True,interruption=interruption,scope='Observer timed out and disconnected; no fresh checkpoint/rejoin claimed')
                (out/'observer-verification.json').write_text(json.dumps(report,indent=2)+'\n')
                runtime.wait(timeout=60);break
            assert not any('tagnet test: FAIL' in t or 'checkpoint native feed: REJECT' in t or 'checkpoint feed: REJECT' in t for t in texts.values()),'Native restore rejected; inspect logs'
            held=re.search(r'checkpoint observer: RESTORE HOLD next=(\d+) source_head=(\d+) lag=(\d+)',texts['watch0'])
            live=read_live(out/'source.live',nonce)
            if live and not battle_started:
                battle_started=True;deadline=time.monotonic()+180
            fresh_held=re.search(r'checkpoint observer: RESTORE HOLD next=(\d+) source_head=(\d+) lag=(\d+)',texts.get('watch1','')) if later else held
            if held and fresh_held and live and (not automatic or 'checkpoint observer: AUTO VERIFIED' in texts.get('watch1','')):
                target=int(held[1]);
                if later:assert int(fresh_held[1])==target,'Later receiver replay ended at a different source input frame'
                assert target==live['boundary']+2*(end-30)+1
                if live['head']>=target+13:break
            time.sleep(.01)
        else:raise AssertionError('TCP observer restore endpoint deadline' if battle_started else 'TCP observer source startup deadline')
        if expire:
            assert report and report.get('expired') and runtime.returncode==0
            return subprocess.CompletedProcess(cmd,runtime.returncode)
        if streaming and repeated:
            committed=re.findall(r'checkpoint repeated recovery: PASS ordinal=(\d+)',texts['watch1']);target_recoveries=len(committed);assert target_recoveries>=3
        first_source_tick=87
        if natural:
            initial=re.findall(r'checkpoint fresh wire: PUBLISHED serial=2 boundary=(\d+) tick=(\d+)',texts['host']);assert len(initial)==1
            initial_boundary,first_source_tick=map(int,initial[0]);assert first_source_tick>=31 and initial_boundary==live['boundary']+2*(first_source_tick-30)
        if '--checkpoint-dynamic-source' in cmd:
            bindings=list(map(int,re.findall(r'checkpoint whole fresh bind: PASS source_tick=(\d+)',texts['watch1'])));assert len(bindings)==(2*(target_recoveries+1) if repeated else 2 if late_entry else 4) and (bindings[0]>=first_source_tick if late_entry else bindings[:2]==[87,87]) and all(bindings[i]==bindings[i+1] for i in range(0,len(bindings),2))
            if repeated:
                holds=list(map(int,re.findall(r'checkpoint pressure: HOLD tick=(\d+)',texts['watch1'])));assert len(holds)==target_recoveries
                windows=[(bindings[2*i],holds[i]-1) for i in range(target_recoveries)]+[(bindings[-1],end)]
            later=int(bindings[-1]);assert first_source_tick<=later<=(end if streaming else 1200 if end==1800 else 900)
        before=live
        # Parse the completed source once per verification. Every receiver is
        # still fully parsed and validated, and the freshness gate is unchanged.
        streams=[read_stream(out/'export-host.tail',end)]
        effects=[read_audit(out/'export-host.effects.jsonl',end,31)]
        for name in (('export-guest','observer','fresh-observer') if later else ('export-guest','observer')):
            if repeated and name=='fresh-observer':
                chosen=lambda rows:{t:g for t,g in rows.items() if any(lo<=t<=hi for lo,hi in windows)}
                state=compare_states((streams[0][0],chosen(streams[0][1])),read_stream(out/(name+'.tail'),end,windows=windows),end,out/(name+'-tcp-state-comparison.json'))
                fx=compare_effects(chosen(effects[0]),read_audit(out/(name+'.effects.jsonl'),end,31,windows=windows),end,out/(name+'-tcp-effects-comparison.json'))
                assert state['match'] and fx['match'],(state,fx)
            else:
                state=compare_states(streams[0],read_stream(out/(name+'.tail'),end,later if name=='fresh-observer' else None),end,out/(name+'-tcp-state-comparison.json'),from_tick=later if name=='fresh-observer' else None)
                assert state['match'],state
                fx=compare_effects(effects[0],read_audit(out/(name+'.effects.jsonl'),end,31,later if name=='fresh-observer' else None),end,out/(name+'-tcp-effects-comparison.json'),from_tick=later if name=='fresh-observer' else None)
                assert fx['match'],fx
        after=read_live(out/'source.live',nonce)
        assert after and runtime.poll() is None
        if streaming:
            # Both native consumers checked live freshness and resumed themselves.
            # File comparison is historical diagnostics, not an admission gate.
            for role in ('watch0','watch1'):
                text=logs[role].read_text(errors='replace');gate=re.search(r'checkpoint observer: RESTORE HOLD next=(\d+) source_head=(\d+) lag=(\d+)',text)
                assert gate and int(gate[1])==target and 0<=int(gate[3])<=120
                assert ('checkpoint observer: AUTO VERIFIED source_frame='+str(target-1)+' ') in text and 'checkpoint observer: FOLLOW RESUMED' in text
            assert after['head']>=before['head']
        else:assert 0<=after['head']-target<=120,'Matched endpoint became stale'
        report=dict(matched=True,interruption=interruption,through=end,canonical_samples=len(streams[0][1]),effect_samples=len(effects[0]),next=target,
                    source_head_before=before['head'],source_head_after=after['head'],lag=after['head']-target,
                    scope='Prepared stock-fighter native reconstruction in one source room over TCP; files only for independent diagnostics and release signal; no admission or continuous spectator claim')
        if streaming:report['native_both_verified']=True;report['diagnostic_source_advance']=after['head']-before['head']
        if late_entry:
            clocks=re.findall(r'checkpoint wire clock: PASS serial=(\d+) source_tick=(\d+) boundary=(\d+)',texts['watch1']);assert len(clocks)==(target_recoveries+1 if repeated else 1)
            report['selected_generation']=int(clocks[0][0]);report['entry_source_tick']=int(clocks[0][1]);report['entry_boundary']=int(clocks[0][2]);assert report['entry_source_tick']==bindings[0]
            report['wire_clock_chain']=True
        if 'watch1:BT3_CHECKPOINT_MINIMAL_SCENE_TEST=1' in cmd:
            anchors=re.findall(r'checkpoint later restore: APPLIED source_tick=\d+ local_anchor=(\d+)',texts['watch1']);assert len(anchors)>=2 and anchors[0]==anchors[1]
            report['initial_anchor']=int(anchors[0]);report['minimal_scene']=True
        if repeated:
            report['recovery_windows']=windows;report['recovery_target']=target_recoveries;report['streaming_recovery']=streaming;report['recovery_minimum']=3 if streaming else 2;report['rearm_max_lead']=7 if streaming else 120
            report['selected_generation']=int(re.findall(r'checkpoint repeated recovery: PASS ordinal='+str(target_recoveries)+r' serial=(\d+)',texts['watch1'])[-1])
        (out/'observer-verification.json').write_text(json.dumps(report,indent=2)+'\n')
        print('TCP observer independent live state comparison:',report,flush=True)
        if not streaming:(out/'observer.release').write_text(nonce)
        if later and not automatic:(out/'fresh-observer.release').write_text(nonce)
        if '--checkpoint-watch-follow' in cmd:
            until=time.monotonic()+30
            while time.monotonic()<until:
                if streaming:archive_published(out,logs['host'].read_text(errors='replace'))
                text=logs['watch0'].read_text(errors='replace')
                progress=re.search(r'FOLLOW PROGRESS consumed_delta=(\d+) accepted=(\d+) cache_rows=(\d+)',text)
                fresh_progress=re.search(r'FOLLOW PROGRESS consumed_delta=(\d+) accepted=(\d+) cache_rows=(\d+)',logs['watch1'].read_text(errors='replace')) if later else progress
                if progress and fresh_progress:
                    if later:
                        wanted=2*(end-later)+600 if end>900 else 2340
                        assert int(fresh_progress[1])>=wanted and int(fresh_progress[2])>=wanted-256 and int(fresh_progress[3])<=600
                    wanted=2*(end-30)+600 if end>900 else 2340
                    assert int(progress[1])>=wanted and int(progress[2])>=wanted-256 and int(progress[3])<=600
                    if later:report['automatic_verification']=automatic;report['later_source_tick']=later;report['later_receiver_matched']=True;report['later_continued_delta']=int(fresh_progress[1])
                    report['continued_delta']=int(progress[1]);report['accepted_rows']=int(progress[2]);report['cache_rows']=int(progress[3])
                    report['scope']=f'Prepared native TCP follow: state matched through tick {end}, then continued consuming beyond the comparison endpoint; no player admission or arbitrary long-session proof'
                    (out/'observer-verification.json').write_text(json.dumps(report,indent=2)+'\n');break
                assert runtime.poll() is None,'Runtime exited before follow progress'
                time.sleep(.01)
            else:raise AssertionError('Receiver failed to continue after verified endpoint')
        if automatic:assert not (out/'fresh-observer.release').exists(),'Automatic receiver used file release'
        if streaming:assert not (out/'observer.release').exists(),'Native incumbent used diagnostic release file'
        runtime.wait(timeout=60)
    finally:
        # Cleanup must not label a failed independent comparison VERIFIED.
        if report and report.get('matched'):
            if not streaming:(out/'observer.release').write_text(nonce)
            if not automatic:(out/'fresh-observer.release').write_text(nonce)
        (out/'observer.finish').write_text(nonce)
        try:runtime.wait(timeout=30)
        except subprocess.TimeoutExpired:
            # This runtime and its child games belong exclusively to this fixture.
            if os.name=='nt':subprocess.run(['taskkill','/PID',str(runtime.pid),'/T','/F'],stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL)
            else:runtime.kill()
            runtime.wait(timeout=10)
    assert report is not None and runtime.returncode==0,(report,runtime.returncode)
    return subprocess.CompletedProcess(cmd,runtime.returncode)
