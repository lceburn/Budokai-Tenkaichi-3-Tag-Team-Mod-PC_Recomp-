"""Same-host overlapping source/receiver fixture. No source-room admission."""
import json,struct,time,subprocess
from tag_checkpoint_archive import checksum
from tag_checkpoint_continuation import read_stream
from tag_checkpoint_effect_audits import read_audit

def read_live(path,nonce):
    try:p=path.read_bytes()
    except OSError:return None
    if len(p)!=128 or p[:8]!=b'TCLIVE01' or struct.unpack_from('<I',p,8)[0]!=128 or struct.unpack_from('<Q',p,120)[0]!=checksum(p[:120]):return None
    build,assets,epoch,serial,snapshot,boundary,run,sequence,oldest,head,frame,stamp,frequency=struct.unpack_from('<13Q',p,16)
    mask=struct.unpack_from('<I',p,12)[0]
    if not mask or mask>>10 or not all((build,assets,epoch,serial,snapshot,stamp,frequency)) or run!=int(nonce,16) or not sequence or not boundary<oldest<=head<=frame or head-oldest>600 or frame-head>600:return None
    return dict(build=build,data=assets,epoch=epoch,serial=serial,snapshot=snapshot,boundary=boundary,sequence=sequence,oldest=oldest,head=head,frame=frame)

def run_overlap(source,cmd,root,out,label,end,nonce):
    receiver=None;report=None;deadline=time.monotonic()+180
    try:
        receiver=subprocess.Popen(cmd,cwd=root)
        while time.monotonic()<deadline:
            if source.poll() is not None:raise AssertionError('Source exited before concurrent verification')
            if receiver.poll() is not None:raise AssertionError('Receiver exited before concurrent verification')
            logs={role:(root/'port/build/tag-online'/(label+'-import')/('bt4-'+role+'.log')) for role in ('host','guest')}
            texts={role:p.read_text(errors='replace') if p.exists() else '' for role,p in logs.items()}
            if any('checkpoint concurrent: REJECT' in p or 'checkpoint native feed: REJECT' in p or 'tagnet test: FAIL' in p for p in texts.values()):raise AssertionError('Concurrent native fixture rejected; inspect receiver logs')
            live=read_live(out/'source.live',nonce)
            if live and all('checkpoint concurrent: ENDPOINT HOLD' in p for p in texts.values()):
                target=live['boundary']+2*(end-30)+1
                if live['head']>=target+13:break
            time.sleep(.01)
        else:raise AssertionError('Concurrent endpoint deadline')
        before=live
        observations={};effects={}
        for phase in ('export','import'):
            for role in ('host','guest'):
                key=phase+'-'+role
                observations[key]=read_stream(out/(key+'.tail'),end)
                effects[key]=read_audit(out/(key+'.effects.jsonl'),end,31)
        reference=observations['export-host'];reference_fx=effects['export-host']
        for key,value in observations.items():
            assert value==reference,('Concurrent canonical state differs',key)
            assert effects[key]==reference_fx,('Concurrent effect state differs',key)
        after=read_live(out/'source.live',nonce)
        assert after and source.poll() is None and receiver.poll() is None
        lag=after['head']-target
        assert 0<=lag<=120,('State matched but receiver endpoint became stale',lag)
        report=dict(matched=True,simultaneous_processes=True,source_alive_at_verification=True,receiver_alive_at_verification=True,through_native_tick=end,canonical_samples=len(reference[1]),effect_samples=len(reference_fx),applied_next=target,head_before_comparison=before['head'],head_after_comparison=after['head'],lag_at_verification=lag,nonce=nonce,scope='Same-host file bridge and independent rooms; no source-room membership/admission or cross-machine clock protocol')
        (out/'concurrent-verification.json').write_text(json.dumps(report,indent=2)+chr(10))
        print('CONCURRENT independent state match while source remains live:',report,flush=True)
        (out/'receiver.release').write_text(nonce)
        # Existing source keeps playing after verification; no join wait or rewind.
        until=time.monotonic()+10
        while time.monotonic()<until:
            live=read_live(out/'source.live',nonce)
            source_guest=root/'port/build/tag-online'/(label+'-export')/'bt4-guest.log'
            delivered=source_guest.exists() and 'checkpoint feed: DELIVERY FOLLOW PASS rows=1024' in source_guest.read_text(errors='replace')
            if live and live['head']>=after['head']+32 and delivered:break
            if source.poll() is not None:raise AssertionError('Source exited immediately after verification')
            time.sleep(.01)
        else:raise AssertionError('Source failed to advance after verification')
        report['source_head_after_verification']=live['head'];(out/'concurrent-verification.json').write_text(json.dumps(report,indent=2)+chr(10))
    finally:
        (out/'receiver.release').write_text(nonce)
        (out/'receiver.finish').write_text(nonce)
        (out/'source.finish').write_text(nonce)
        if receiver is not None:receiver.wait(timeout=30)
        source.wait(timeout=30)
    assert report is not None and source.returncode==0 and receiver.returncode==0,(source.returncode,receiver.returncode)
    return subprocess.CompletedProcess(cmd,receiver.returncode)
