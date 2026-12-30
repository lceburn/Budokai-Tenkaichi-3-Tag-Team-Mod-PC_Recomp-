"""Exercise live roster admission and R3 through the normal manual input relay."""
from pathlib import Path
import os, subprocess, sys, time, uuid
root=Path(__file__).resolve().parents[2]


def run(data,port,selection=-4,costume=0):
    # -4 is native 3 -> 4. Index 0 uses the linked two-form test library.
    if selection>0:raise ValueError("Specify a negative roster index or 0 for the linked fixture")
    custom=selection==0
    key,base=(512,512) if custom else (1024,-1-selection)
    jobs={}
    prefix='stock-'+uuid.uuid4().hex[:10]
    print(prefix,flush=True)
    def start(role):
        label=prefix+'-'+role
        cmd=[sys.executable,'-B','-u',str(Path(__file__).with_name('tag_checkpoint_direct_producer.py')),
             '--data',str(data),'--independent','--manual-seat','--end','2400','--fighters','5',
             '--port',str(port),'--preview-role','player' if role=='late' else role,'--label',label]
        if role=='host':
            cmd+=['--demo-fighter','slot','--starting-bots','idle','idle']
        else:
            cmd+=['--pad-probe','--demo-fighter','library','--library',str(data),'--fighter-index',str(selection if role=='player' else -1)]
        if role=='player' and costume:
            cmd+=['--loadout',str(costume)]+['0']*8
        jobs[role]=(subprocess.Popen(cmd,stdin=subprocess.DEVNULL,cwd=root,
                    env=dict(os.environ,BT3_FFA_STOCK_R3_TEST='1',BT3_FFA_FORM_CHARGE='1' if base==29 else '')),root/'port/build/tag-online'/label)

    def wait(peer,marker,timeout=130,after=None):
        role='late' if peer=='late' else 'player' if peer=='watch0' else 'host'
        if role=='late':peer='watch0'
        folder=jobs[role][1]
        until=time.monotonic()+timeout
        while time.monotonic()<until:
            if any(p.poll() is not None for p,_ in jobs.values()):raise RuntimeError('unexpected exit')
            path=folder/('retry' if (folder/'retry').exists() else '')/'clients'/('bt4-'+peer+'.log')
            if path.exists():
                text=path.read_text(errors='replace')
                if any(m in text for m in ('went out of sync','desync detected','tagnet test: FAIL')):raise RuntimeError(peer)
                if marker in (text.partition(after)[2] if after else text):
                    print(role,peer,marker,flush=True)
                    return
            time.sleep(.5)
        raise TimeoutError((peer,marker))

    try:
        start('host')
        wait('host','checkpoint fresh wire: PUBLISHED serial=1',300)
        start('player')
        wait('watch0','manual relay: device read seat=')
        changed=f'key={key} character={base+1} '
        for fighter in (base,base+1):
            for peer in ('host','guest','watch0'):
                wait(peer,f'key={key} character={fighter} ')
        wait('host','checkpoint fresh wire: PUBLISHED',after=changed)
        start('late')
        wait('late',f'FFA warm form actor=2 selected={base} active={base+1} ')
        wait('late','AUTO VERIFIED')
        wait('late','manual relay: device read seat=3')
        time.sleep(6)
        for peer in ('host','guest','watch0','late'):
            wait(peer,changed)
        print('PASS R3 and second player after transformation',flush=True)
    finally:
        for proc,folder in reversed(list(jobs.values())):
            if proc.poll() is None and folder.exists():(folder/'stop.request').touch()
            proc.wait(timeout=50)


if __name__=='__main__':
    run(Path(sys.argv[1]).resolve(),int(sys.argv[2]) if len(sys.argv)>2 else 19369,int(sys.argv[3]) if len(sys.argv)>3 else -4,int(sys.argv[4]) if len(sys.argv)>4 else 0)
