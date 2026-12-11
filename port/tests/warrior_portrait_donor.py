"""Run portrait donor mapping against a private temporary metadata-only library."""
import os
import pathlib
import subprocess
import sys
import tempfile

exe, source = map(pathlib.Path, sys.argv[1:3])
with tempfile.TemporaryDirectory() as temporary:
    root = pathlib.Path(temporary)
    (root/'native-disc.json').write_bytes((source/'native-disc.json').read_bytes())
    (root/'native-roster.tsv').write_text('0\tGoku (End)\t\n52\tGohan (Adult)\t\n80\tVegeta (Scouter)\t\n')
    (root/'pzs4us1').mkdir()
    (root/'pzs4us1/00003.bin').write_bytes((source/'pzs4us1/00003.bin').read_bytes())
    resources = ['Fighter_1p.pak', 'Fighter_2p.pak', 'Fighter_1p_dmg.pak',
                 'Fighter_2p_dmg.pak', 'Fighter_anm.pak', 'Fighter_eff.pak',
                 'pzs3us1/00001.bin', 'pzs3us1/00002.bin', 'Fighter_img.cdbt']
    for name, extra in [('Default', ''), ('Override', 'portrait=Vegeta (Scouter)\n'), ('Reset', 'portrait=\n')]:
        folder = root/'mods'/name
        folder.mkdir(parents=True)
        (folder/'warrior.txt').write_text('name='+name+'\nbody=Goku (End)\nmoves=Goku (End)\nstyle=Gohan (Adult)\nvoice=Goku (End)\n'+extra)
        link = 'trans0=1,0,2,-1,0,@Override\n' if name=='Default' else 'trans0=0,1,1,-1,0,@Default\n' if name=='Override' else ''
        (folder/'mod.txt').write_text('mode=new\n'+link)
        (folder/'.warrior_built').write_text('#warrior 47\n'+'\n'.join(resources)+'\n')
        for resource in resources:
            target = folder/resource
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(b'abc')
    (root/'mods/enabled.txt').write_text('Default\nOverride\nReset\n')
    subprocess.run([str(exe.resolve()), '3'], env=os.environ|{'BT3_DATA':str(root),'BT3_WARRIOR_MODELS':'1'}, check=True)
