"""Standalone coordinator for a trusted group."""
import ipaddress
import socket
import time
import os
from pathlib import Path
import sys
import tempfile


def announce_map(parent,stage):
    import ctypes as ct
    hwnd,pid=map(int,parent.split(','))
    window=ct.c_void_p(hwnd)
    owner=ct.c_ulong()
    user=ct.windll.user32
    if not user.GetWindowThreadProcessId(window,ct.byref(owner)) or owner.value!=pid:
        raise SystemExit(17)
    if not user.SetPropW(window,'TagTeam.PendingMap',ct.c_void_p(stage+1)):
        raise SystemExit(17)


def wait_for_match(ip,restarting=False,parent=None):
    # Query only the supplied endpoint. Refuse unrelated services and wait
    # for an actual checkpoint during a coordinated restart.
    deadline=time.monotonic()+(90 if restarting else 15)
    while True:
        try:
            with socket.create_connection((str(ip),19358),timeout=4) as conn:
                conn.sendall(bytes((0,0,0,8))+(b'FFAM' if parent else b'FFA?'))
                response=b''
                while len(response)<8:
                    part=conn.recv(8-len(response))
                    if not part:raise ConnectionError('No server reply')
                    response+=part
                if parent and response==bytes((0,0,0,12))+b'FFA!':
                    while len(response)<12:
                        part=conn.recv(12-len(response))
                        if not part:raise ConnectionError('Missing map')
                        response+=part
                    stage=int.from_bytes(response[8:],'big')
                    if stage>=99:raise SystemExit(17)
                    announce_map(parent,stage)
                    return
                if response==bytes((0,0,0,8))+b'FFA!':return
                if response!=bytes((0,0,0,8))+b'FFA.':raise SystemExit(17)
        except OSError:
            if not restarting:raise SystemExit(17)
        if time.monotonic()>=deadline:raise SystemExit(17)
        time.sleep(1)


def lobby_options(argv):
    if len(argv)!=3:
        raise ValueError('Invalid dedicated server setup.')
    address,setup,selection=map(int,argv)
    capacity=10 if setup&4 else 5
    count=(setup>>4)&15
    if not 0<=setup<1<<28 or count>capacity or (setup&3)==3 or not -250<=selection<12:
        raise ValueError('Invalid dedicated server setup.')
    levels=('easy','normal','hard','idle')
    return (ipaddress.IPv4Address(address), (('3' if capacity==10 else '1'),'2','4')[setup&3],
            selection,1+((setup>>3)&1),[levels[(setup>>(8+2*i))&3] for i in range(count)])


# Standalone defaults. In-game hosts supply the actual stage grid for their disc.
PREVIEW_MAPS=(0,1,2,5)

def map_options(encoded):
    stage,*maps=map(int,encoded.split(','))
    if not maps or stage not in maps or len(set(maps))!=len(maps) or any(i<0 or i>=99 or i==35 for i in maps):
        raise ValueError('Invalid dedicated stage list')
    return stage,maps


def preview_address(ip):
    # Local, VPN and unicast Internet addresses. Binding still uses a
    # specific local interface and never opens a router or firewall.
    if (not int(ip)>>24 or ip.is_multicast or ip.is_reserved or ip.is_link_local
            or not (ip.is_global or any(ip in ipaddress.IPv4Network(net) for net in
                ('10.0.0.0/8','172.16.0.0/12','192.168.0.0/16','100.64.0.0/10','127.0.0.0/8')))):
        raise ValueError('Use a valid host IPv4 address.')
    return ip


def starting_roster(extra,bots):
    owner,*roster=map(int,extra.split(','))
    if len(roster)==20:
        choices=('easy','normal','hard','veryhard','zhard','idle')
        if any(i<0 or i>=len(choices) for i in roster[10:]):
            raise ValueError('Invalid starting bot difficulty')
        bots=[choices[i] for i in roster[10:10+len(bots)]]
        roster=roster[:10]
    if owner<=0 or len(roster)!=10 or any(i<-1 or i>=250 for i in roster):
        raise ValueError('Invalid starting bot choices')
    return owner,roster,bots


def main():
    if sys.argv[1:2]==['--runtime']:
        del sys.argv[1]
        import tag_online_runtime
        return
    from tag_checkpoint_direct_producer import main as launch
    root=Path(sys.executable).resolve().parents[1]
    os.chdir(root)
    print('Dedicated server preview | persistent FFA / Team Battle | up to eight player seats (experimental) | trusted players only - TCP 19358 has no authentication')
    print('Use matching builds. Host on a local IP. Restrict access to trusted players. Remote joins need reachable TCP 19358.')
    lobby=sys.argv[1:2]==['--lobby']
    roster=[-1]*10
    owner=None
    stage=2
    os.environ['FFA_STAGE_GRID']=','.join(map(str,PREVIEW_MAPS))
    if lobby:
        ip,choice,index,stage,bots=lobby_options(sys.argv[2:5])
        if len(sys.argv)==16 and sys.argv[-2]=='--embed' and choice in ('2','4'):
            handle,pid=map(int,sys.argv.pop().split(','))
            sys.argv.pop()
            if not (0<handle<2**64 and 0<pid<2**32):raise ValueError('Invalid lobby window')
            os.environ['FFA_PARENT_WINDOW']=f'{handle},{pid}'
        if len(sys.argv)==16 and sys.argv[-2]=='--maps' and choice in ('1','3'):
            encoded,sep,extra=sys.argv.pop().partition(':')
            if sep:
                extra,_,rules=extra.partition(':')
                owner,roster,bots=starting_roster(extra,bots)
                if rules:os.environ['FFA_RULES']=rules
            stage,maps=map_options(encoded)
            sys.argv.pop()
            os.environ['FFA_STAGE_GRID']=','.join(map(str,maps))
            print('Available map IDs:',*maps,flush=True)
        loadout=list(map(int,sys.argv[5:]))
        if loadout and (len(loadout)!=9 or not 0<=loadout[0]<4 or any(not 0<=v<=350 for v in loadout[1:])):
            raise ValueError('Invalid costume or equipment.')
    else:
        choice=input('1 Host (5 fighters)   2 Join   3 Host (10 fighters, experimental)   4 Spectate > ').strip()
    role={'1':'host','2':'player','3':'host','4':'player'}.get(choice)
    if not role:raise ValueError('Enter 1, 2, 3 or 4.')
    if role=='host':
        if not lobby:
            teams=int(input('Teams (0 for FFA, or 2 to 5) [0] > ').strip() or '0')
            limit=int(input('Frag limit (0 for unlimited) [0] > ').strip() or '0')
            if teams not in (0,2,3,4,5) or not 0<=limit<=999:raise ValueError('Invalid match rules')
            os.environ['FFA_RULES']=f'{teams},{limit},1'+',0'*10
        print('Use ~ for bot controls, map changes and restart. Idle bots remain on the field.')
    if not lobby:
        ip=ipaddress.IPv4Address(input('Host IPv4 address > ').strip())
    preview_address(ip)
    # Fail before opening a black embedded view on an unreachable LAN IP.
    if role=='player':wait_for_match(ip,parent=os.environ.get('FFA_PARENT_WINDOW'))
    data=root/'gamedata'
    if not (data/'native-roster.tsv').is_file():
        raise ValueError('Finish normal game setup first.')
    print('First startup can take several minutes. Use the normal Online Lobby first on each PC to prepare game data.')
    print('Host address',ip,' TCP 19358')
    args=['--data',str(data),'--independent','--manual-seat','--fighters','10' if choice=='3' else '5','--end','2400',
          '--port','19358','--preview-address',str(ip),'--preview-role',role,
          '--label']
    if lobby and role=='host':args+=['--starting-bots',*bots]
    if choice=='4':args+=['--spectate']
    elif role=='player':
        if not lobby:
            from tag_demo_library import export
            names=export(data)
            for i,name in enumerate(names,1):
                print(i,name)
            index=int(input('Choose a saved base fighter > '))-1
            if not 0<=index<len(names):raise ValueError('Invalid fighter number')
        if lobby and loadout:args+=['--loadout',*map(str,loadout)]
        args+=['--demo-fighter','library','--library',str(data),'--fighter-index',str(index)]
    sessions=root/'port/build/tag-online'
    sessions.mkdir(parents=True,exist_ok=True)
    # Only the same launcher process joining its own local server may
    # send menu commands. No commands are accepted from network packets.
    if role=='host' and owner:
        path=sessions/f'owner-{owner}.txt'
        path.with_suffix('.cmd').unlink(missing_ok=True)
        path.write_text(str(ip))
        os.environ['FFA_CONTROL_PATH']=str(path.with_suffix('.cmd'))
    elif role=='player' and lobby and choice=='2' and os.environ.get('FFA_PARENT_WINDOW'):
        parent=int(os.environ['FFA_PARENT_WINDOW'].split(',')[1])
        path=sessions/f'owner-{parent}.txt'
        if path.is_file() and path.read_text()==str(ip):
            os.environ['FFA_ADMIN_PATH']=str(path.with_suffix('.cmd'))
    while True:
        if role=='host':os.environ['FFA_BOT_CHOICES']=','.join(map(str,roster))
        with tempfile.TemporaryDirectory(prefix='preview-',dir=sessions,ignore_cleanup_errors=True) as session:
            current=args.copy()
            current.insert(current.index('--label')+1,Path(session).name)
            sys.argv[1:]=current+['--map-id',str(stage)]
            action=launch()
            if role!='host':
                if action!='rejoin':return
                # Wait for the old listener to drain and the new one to bind.
                time.sleep(4)
                wait_for_match(ip,True)
                continue
            if 'FFA_NEXT_BOTS' in os.environ and '--starting-bots' in args:
                bots=[]
                roster[:]=[-1]*10
                for entry in filter(None,os.environ.pop('FFA_NEXT_BOTS').split(',')):
                    fighter,level=entry.split(':')
                    roster[len(bots)]=int(fighter)
                    bots.append(level)
                args[args.index('--starting-bots')+1:]=bots
            if isinstance(action,tuple) and action[0]=='map':
                stage=action[1]
                print('Changing to map',stage,flush=True)
            elif action!='restart':
                if role=='host' and owner:path.unlink(missing_ok=True)
                return
        print('Restarting server. Connected players will attempt to rejoin.',flush=True)


if __name__=='__main__':
    try:
        main()
    except Exception as error:
        print('Preview stopped.',error)
        if not os.environ.get('FFA_PARENT_WINDOW') and '--embed' not in sys.argv and sys.stdin and sys.stdin.isatty():input('Press Enter to close.')
        raise
