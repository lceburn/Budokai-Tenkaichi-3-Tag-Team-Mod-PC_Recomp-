"""Standalone coordinator for a trusted private network."""
import ipaddress
import os
from pathlib import Path
import sys
import tempfile


def main():
    if sys.argv[1:2]==['--runtime']:
        del sys.argv[1]
        import tag_online_runtime
        return
    from tag_checkpoint_direct_producer import main as launch
    root=Path(sys.executable).resolve().parents[1]
    os.chdir(root)
    print('Dedicated server preview | 90 seconds | one player | trusted private network only')
    print('Use matching builds. Do not forward ports. Close the regular game first.')
    role={'1':'host','2':'player'}.get(input('1 Host   2 Join > ').strip())
    if not role:raise ValueError('Enter 1 or 2.')
    ip=ipaddress.IPv4Address(input('Host private IPv4 address > ').strip())
    if not any(ip in ipaddress.ip_network(net) for net in
               ('10.0.0.0/8','172.16.0.0/12','192.168.0.0/16','100.64.0.0/10','127.0.0.0/8')):
        raise ValueError('Use a private LAN or VPN address.')
    data=root/'gamedata'
    if not (data/'native-roster.tsv').is_file():
        raise ValueError('Finish normal game setup first.')
    print('First startup can take several minutes. Use the normal Online Lobby first on each PC to prepare game data.')
    print('Host address',ip,' TCP 19358')
    args=['--data',str(data),'--independent','--manual-seat','--end','2400',
          '--port','19358','--preview-address',str(ip),'--preview-role',role,
          '--label']
    if role=='player':
        from tag_demo_library import export
        names=export(data)
        for i,name in enumerate(names,1):
            print(i,name)
        index=int(input('Choose a saved base fighter > '))-1
        if not 0<=index<len(names):raise ValueError('Invalid fighter number')
        args+=['--demo-fighter','library','--library',str(data),'--fighter-index',str(index)]
    sessions=root/'port/build/tag-online'
    sessions.mkdir(parents=True,exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='preview-',dir=sessions,ignore_cleanup_errors=True) as session:
        args.insert(args.index('--label')+1,Path(session).name)
        sys.argv[1:]=args
        launch()


if __name__=='__main__':
    try:
        main()
    except Exception as error:
        print('Preview stopped.',error)
        if sys.stdin.isatty():input('Press Enter to close.')
        raise
