"""Local demo only. Read the selected enabled library without editing it."""
import os,sys
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[2]
PROBE = ROOT / 'port/build/checkpoint-probe'
DEFAULT = ROOT.parent.parent / 'iceburn-import/Tenkaichi/gamedata-bt4'


if getattr(sys,'frozen',False):
    PROBE=Path(sys.executable).resolve().parents[1]/'engine'
    DEFAULT=PROBE.parent/'gamedata'

def export(data, *args):
    env = {k:v for k,v in os.environ.items() if not k.startswith('BT3_')}
    env.update(BT3_DATA=str(data.resolve()), BT3_WARRIOR_MODELS='1',
               BT3_WARRIOR_NATIVE_HEAD_TEST='1', BT3_WARRIOR_NATIVE_BODY_TEST='1')
    result = subprocess.run([PROBE/'demo-export.exe', *args], env=env,
                            capture_output=True, encoding='utf8', errors='replace')
    if result.returncode:
        message = result.stderr.strip().splitlines()
        raise ValueError(message[-1] if message else 'Cannot export this fighter. Try its base form.')
    return result.stdout.splitlines()


def choose(out):
    import tkinter as tk
    from tkinter import ttk, filedialog, messagebox
    window = tk.Tk()
    window.title('Z-Warriors   |   Local server demo')
    window.geometry('620x430')
    window.minsize(480,380)
    panel = ttk.Frame(window, padding=20)
    panel.pack(fill='both',expand=True)
    path = tk.StringVar()
    result = []
    ttk.Label(panel,text='Choose a saved fighter',font=('Segoe UI',16,'bold')).pack(anchor='w')
    ttk.Label(panel,text='Pick a base form. Linked forms travel with it. Your saves stay unchanged.').pack(anchor='w',pady=6)
    ttk.Label(panel,textvariable=path,wraplength=560).pack(anchor='w',pady=5)
    entries = tk.Listbox(panel,font=('Segoe UI',11),exportselection=False)
    entries.pack(fill='both',expand=True,pady=6)

    def load(folder):
        for candidate in (folder,folder/'gamedata',folder.parent):
            if (candidate/'mods/enabled.txt').is_file():
                folder=candidate
                break
        try:
            names=export(folder)
        except (ValueError,OSError) as error:
            messagebox.showerror('Cannot open library',str(error),parent=window)
            return
        path.set(str(folder))
        entries.delete(0,'end')
        for i,name in enumerate(names):
            entries.insert('end',f'  {i+1:02}    {name}')
        entries.selection_set(0)

    def browse():
        folder=filedialog.askdirectory(parent=window,title='Select the game, gamedata or mods folder',mustexist=True)
        if folder:load(Path(folder))

    def play():
        if not entries.curselection():return
        i=entries.curselection()[0]
        try:
            result.append(pack(Path(path.get()),i,out,entries.get(i)[8:]))
        except (ValueError,OSError) as error:
            messagebox.showerror('Cannot join with this form',str(error),parent=window)
            return
        window.destroy()

    ttk.Button(panel,text='Choose library folder...',command=browse).pack(side='left')
    ttk.Button(panel,text='Join match',command=play).pack(side='right')
    ttk.Button(panel,text='Cancel',command=window.destroy).pack(side='right',padx=8)
    entries.bind('<Double-Button-1>',lambda event:play())
    window.bind('<Return>',lambda event:play())
    window.bind('<Escape>',lambda event:window.destroy())
    if DEFAULT.is_dir():load(DEFAULT)
    else:window.after(100,browse)
    window.mainloop()
    return result[0] if result else None


def bind_loadout(dest,loadout):
    import struct
    selected,=(dest/'selected.form').read_bytes()
    values=list(loadout) if loadout is not None else [0]*9
    if len(values)!=9 or not 0<=values[0]<4 or any(not 0<=v<=350 for v in values[1:]):
        raise ValueError('Invalid costume or equipment.')
    if selected or any(values):
        package=dest/'selected.wnp'
        with package.open('r+b') as f:
            if f.read(8)!=b'TTWPK001' or selected>=int.from_bytes(f.read(4),'big'):
                raise ValueError('Invalid fighter form.')
            f.seek(0)
            f.write(b'TTWFFA01')
            f.seek(0,2)
            f.write(struct.pack('>4s10I',b'FFA1',selected,*values))
        # A regular recipe rebuilds resources only. Send the complete
        # verified selection for a non-default loadout.
        (dest/'selected.wnr').unlink(missing_ok=True)


def pack(folder,index,out,expected=None,loadout=None):
    # An export attempt gets its own directory so retries cannot inherit a recipe.
    import tempfile
    dest=Path(tempfile.mkdtemp(dir=out,prefix='fighter-'))
    if index<0:
        import struct
        roster=-1-index
        values=list(loadout) if loadout is not None else [0]*9
        if not 0<=roster<250 or len(values)!=9 or not 0<=values[0]<4 or any(not 0<=i<=350 for i in values[1:]):
            raise ValueError('Invalid roster fighter or equipment.')
        (dest/'selected.wnp').write_bytes(struct.pack('>8s10I',b'TTWSTK01',roster,*values))
        print('Joining with native roster fighter',roster,flush=True)
        return dest
    name,=export(folder,str(index),str(dest))
    bind_loadout(dest,loadout)
    if expected is not None and name!=expected:
        raise ValueError('The library changed. Choose the folder again.')
    print('Joining with',name,flush=True)
    return dest

def edit_test_copy(folder):
    slot=folder/'mods/Slot01'
    src=slot/'warrior.txt'
    assert src.resolve().is_relative_to(folder) and not src.is_symlink()
    raw=src.read_bytes()
    assert b'moves=Nail' in raw and b',215,152,73' in raw
    edited=raw.replace(b'moves=Nail',b'moves=Burter').replace(b',215,152,73',b',90,142,207')
    src.write_bytes(edited)
    try:
        export(folder,'--generate-test','Edited')
    finally:
        src.write_bytes(raw)
    for suffix in ('1p.pak','anm.pak'):
        file='Goku_24_'+suffix
        assert (slot/file).read_bytes()!=next((folder/'mods/Edited').glob('Goku_*_'+suffix)).read_bytes(),file
    (folder/'mods/enabled.txt').write_text('Edited\n')
    return pack(folder,0,folder,'Slot 01')
