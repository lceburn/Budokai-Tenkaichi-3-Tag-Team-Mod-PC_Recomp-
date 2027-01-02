import contextlib
import io
from pathlib import Path
import tempfile
import unittest

from tag_checkpoint_direct_producer import PreviewConsole, preview_settings, preview_scores


class PreviewTest(unittest.TestCase):
    def test_round_controls(self):
        from unittest.mock import patch
        with tempfile.TemporaryDirectory() as tmp, patch.dict('os.environ', {'FFA_RULES':'3,25,1,1,2'+',0'*8}):
            path=Path(tmp)/'bots'
            c=PreviewConsole(dict.fromkeys(range(5)),path)
            rules=Path(str(path)+'.rules')
            self.assertEqual(rules.read_bytes()[:8],bytes([3,25,0,1,3,0,1,2]))
            self.assertEqual(c.menu(bytes([8,0])),'restart')
            c.menu(bytes([9,0,0]))
            self.assertEqual(c.limit,0)
            c.menu(bytes([9,255,255]))
            self.assertEqual(c.limit,0)
            c.menu(bytes([10,1,255,3]))
            self.assertEqual(rules.read_bytes()[7],3)
            c.event(b'dual offer seat=1 start=3000')
            c.menu(bytes([10,1,255,2]))
            self.assertEqual(rules.read_bytes()[7],3)

    def test_roster_selection(self):
        import struct
        from tag_demo_library import pack
        with tempfile.TemporaryDirectory() as tmp:
            for index in (-1,-4):
                values=[1,12,23,0,0,0,0,0,0]
                folder=pack(tmp,index,tmp,loadout=values)
                self.assertEqual((folder/'selected.wnp').read_bytes(),
                                 struct.pack('>8s10I',b'TTWSTK01',-1-index,*values))
                self.assertFalse((folder/'selected.wnr').exists())
            for index,values in [(-251,None),(-4,[4]+[0]*8),(-1,[0]*8),(-1,[0]*8+[351])]:
                with self.assertRaises(ValueError):
                    pack(tmp,index,tmp,loadout=values)

    def test_selection_payload(self):
        from tag_demo_library import bind_loadout
        import struct
        with tempfile.TemporaryDirectory() as tmp:
            folder=Path(tmp)
            pack=folder/'selected.wnp'
            recipe=folder/'selected.wnr'
            form=folder/'selected.form'
            original=b'TTWPK001'+struct.pack('>I',2)+b'fixture'
            pack.write_bytes(original)
            recipe.write_bytes(b'recipe')
            form.write_bytes(bytes(1))
            bind_loadout(folder,None)
            self.assertEqual(pack.read_bytes(),original)
            for invalid in ([4]+[0]*8,[1]+[0]*7,[0,351]+[0]*7,[0,-1]+[0]*7):
                with self.assertRaises(ValueError):bind_loadout(folder,invalid)
            form.write_bytes(bytes([2]))
            with self.assertRaises(ValueError):bind_loadout(folder,[0]*9)
            self.assertEqual(pack.read_bytes(),original)
            self.assertTrue(recipe.exists())
            form.write_bytes(bytes([1]))
            bind_loadout(folder,[1,1,2,3,4,5,6,7,350])
            data=pack.read_bytes()
            self.assertEqual(data[:8],b'TTWFFA01')
            self.assertEqual(data[8:-44],original[8:])
            self.assertEqual(struct.unpack('>4s10I',data[-44:]),(b'FFA1',1,1,1,2,3,4,5,6,7,350))
            self.assertFalse(recipe.exists())

    def test_rejected_join(self):
        from tag_checkpoint_direct_producer import retryable_join
        rejected='checkpoint observer: AUTO VERIFY REJECT host state mismatch/stale boundary'
        self.assertTrue(retryable_join(rejected))
        self.assertFalse(retryable_join('connection closed'))
        self.assertFalse(retryable_join('AUTO VERIFIED source_frame=3124\n'+rejected))
        self.assertFalse(retryable_join('manual relay: device read seat=2\n'+rejected))

    def test_retry_only_once(self):
        import argparse
        import tag_checkpoint_direct_producer as producer
        from unittest.mock import patch
        with patch.object(producer,'run_session',side_effect=producer.RejectedJoin) as session, \
                patch.object(producer.time,'sleep'), contextlib.redirect_stdout(io.StringIO()):
            with self.assertRaises(producer.RejectedJoin):
                producer.run(argparse.Namespace())
            self.assertEqual(session.call_count,2)
            self.assertEqual(session.call_args.kwargs,{'retry':True})

    def test_lobby_settings(self):
        from server_preview import lobby_options
        ip,mode,choice,stage,bots=lobby_options(['2130706433',str(4+8+64+(147<<8)),'-1'])
        self.assertEqual((str(ip),mode,choice,stage,bots),('127.0.0.1','3',-1,2,['idle','easy','normal','hard']))
        with self.assertRaises(ValueError):lobby_options(['1','96','0'])
        with tempfile.TemporaryDirectory() as tmp,contextlib.redirect_stdout(io.StringIO()):
            file=Path(tmp)/'bots.bin'
            prompt=PreviewConsole({i:[0,0] for i in range(10)},file)
            prompt.bot_command('bots 4')
            for slot,difficulty in zip([1,2,6,7],bots):
                prompt.bot_command(f'difficulty {slot} {difficulty}')
            data=file.read_bytes()
            self.assertEqual([data[3+i] for i in (0,1,5,6)],[3,0,1,2])
            self.assertEqual(data[0],99)
            prompt.bot_command('removebot 1')
            self.assertEqual(file.read_bytes()[0],98)
            prompt.bot_command('bots 0')
            self.assertEqual(file.read_bytes()[:2],bytes(2))

    def test_public_address_and_native_levels(self):
        import server_preview as preview
        import ipaddress
        for value in ('8.8.8.8','127.0.0.1','192.168.1.27','100.64.1.2'):
            self.assertEqual(str(preview.preview_address(ipaddress.IPv4Address(value))),value)
        for value in ('0.0.0.0','255.255.255.255','224.0.0.1','169.254.0.1'):
            with self.assertRaises(ValueError):preview.preview_address(ipaddress.IPv4Address(value))
        args='123'+',-1'*10+',0,1,2,3,4,5,0,1,2,3'
        self.assertEqual(preview.starting_roster(args,['easy']*6)[2],
                         ['easy','normal','hard','veryhard','zhard','idle'])
        with self.assertRaises(ValueError):preview.starting_roster(args[:-1]+'6',[])
        prompt=PreviewConsole({0:[0,0],1:[0,0]})
        prompt.bot_command('bots 2')
        prompt.bot_command('difficulty 1 veryhard')
        prompt.bot_command('difficulty 2 zhard')
        self.assertEqual(prompt.levels,{0:'veryhard',1:'zhard'})

    def test_public_join_route(self):
        import server_preview as preview
        import tag_checkpoint_direct_producer as runner
        from unittest.mock import patch
        # Simulate the server response. No packets leave the test machine.
        address='144.12.34.56'
        numeric=str(int(preview.ipaddress.IPv4Address(address)))
        with tempfile.TemporaryDirectory() as tmp, contextlib.ExitStack() as stack:
            root=Path(tmp)
            (root/'gamedata').mkdir()
            (root/'gamedata/native-roster.tsv').touch()
            stack.enter_context(patch.object(preview.sys,'executable',str(root/'engine/ServerPreview.exe')))
            stack.enter_context(patch.object(preview.os,'chdir'))
            stack.enter_context(patch.dict(preview.os.environ,{'FFA_PARENT_WINDOW':''}))
            connect=stack.enter_context(patch.object(preview.socket,'create_connection'))
            connect.return_value.__enter__.return_value.recv.return_value=bytes([0,0,0,8])+b'FFA!'
            launch=stack.enter_context(patch.object(runner,'main',return_value=None))
            for role in ('1','2'):
                args=['ServerPreview.exe','--lobby',numeric,role,'-1']
                with patch.object(preview.sys,'argv',args):
                    preview.main()
                    self.assertEqual(args[args.index('--preview-address')+1],address)
                    self.assertEqual(args[args.index('--port')+1],'19358')
                    self.assertEqual('--spectate' in args,role=='2')
                    self.assertEqual(connect.call_args.args[0],(address,19358))
            self.assertEqual(launch.call_count,2)

    def test_wait_for_match(self):
        import server_preview as preview
        from unittest.mock import patch
        with patch.object(preview.socket,'create_connection') as connect,patch.object(preview.time,'sleep'):
            sock=connect.return_value.__enter__.return_value
            sock.recv.side_effect=[bytes([0,0,0,8])+b'FFA.',bytes([0,0]),bytes([0,8])+b'FFA!']
            preview.wait_for_match('127.0.0.1')
            self.assertEqual(connect.call_count,2)
            with patch.object(preview,'announce_map') as announce:
                sock.recv.side_effect=[bytes([0,0,0,12])+b'FFA!',bytes(2),bytes([0,60])]
                preview.wait_for_match('127.0.0.1',parent='12,34')
                announce.assert_called_once_with('12,34',60)
                sock.recv.side_effect=[bytes([0,0,0,12])+b'FFA!',bytes([0,0,0,99])]
                with self.assertRaises(SystemExit):preview.wait_for_match('127.0.0.1',parent='12,34')
                self.assertEqual(announce.call_count,1)
            sock.recv.side_effect=[b'unrelated']
            with self.assertRaises(SystemExit) as failure:preview.wait_for_match('127.0.0.1')
            self.assertEqual(failure.exception.code,17)
            connect.side_effect=TimeoutError()
            with self.assertRaises(SystemExit):preview.wait_for_match('127.0.0.1')

    def test_score_names(self):
        names={}
        for msg in (b'0 name=Old',b'1 name=Stock',b'0 name=Custom Name'):
            preview_scores(b'FFA label seat='+msg,{},names)
        self.assertEqual(names,{0:'Custom Name',1:'Stock'})

    def test_live_bot_difficulty(self):
        with tempfile.TemporaryDirectory() as tmp:
            path=Path(tmp)/'bot.bin'
            prompt=PreviewConsole({i:[0,0] for i in range(5)},path)
            prompt.roster=[0,31,-1,-1,-1]
            prompt.menu_file=Path(tmp)/'admin.list'
            prompt.bot_command('bots 2')
            prompt.bot_command('difficulty 2 normal')
            baseline=path.read_bytes()
            for choice,wire in enumerate((0,1,2,4,5,3)):
                prompt.menu(bytes([7,0,0,choice]))
                self.assertEqual(path.read_bytes()[3],wire)
                self.assertEqual(path.read_bytes()[4:],baseline[4:])
                self.assertEqual(prompt.menu_file.read_bytes()[-2],choice)
            prompt.menu(bytes([7,0,31,0]))
            prompt.menu(bytes([7,0,0,6]))
            self.assertEqual(prompt.levels[0],'idle')
            prompt.menu(bytes([3,0]))
            prompt.menu(bytes([7,0,0,1]))
            self.assertNotIn(0,prompt.bots)

    def test_host_menu(self):
        prompt=PreviewConsole({i:[0,0] for i in range(5)})
        prompt.names={0:"First",31:"Second"}
        prompt.maps=(1,2,5)
        self.assertEqual(prompt.menu(bytes([6,5])),('map',5))
        self.assertIsNone(prompt.menu(bytes([6,35])))
        prompt.seats={2,3}
        with tempfile.TemporaryDirectory() as root:
            prompt.controls=Path(root)/'bots.bin'
            self.assertIsNone(prompt.menu(bytes([2,0])))
            self.assertEqual(prompt.bots,[0,1,4])
            self.assertEqual(prompt.controls.read_bytes()[13:],bytes([0,0,0,0,1,0,0,0,0,0]))
            prompt.menu(bytes([3,4]))
            prompt.controls=None
        self.assertIsNone(prompt.menu(bytes([2,250])))
        with contextlib.redirect_stdout(io.StringIO()):
            prompt.menu(bytes([3,0]))
            self.assertEqual(prompt.bots,[1])
            prompt.menu(bytes([3,4]))
            self.assertEqual(prompt.bots,[1])
            prompt.menu(b'2')
            self.assertEqual(len(prompt.bots),2)
        self.assertIsNone(prompt.menu(b'bad'))

    def test_stage_grid(self):
        from server_preview import map_options
        stage,grid=map_options('5,0,1,2,5')
        self.assertEqual(stage,5)
        self.assertEqual(map_options('27,2,27'),(27,[2,27]))
        for bad in ('35,35','2,2,35','2,0,1','0,0,0','99,99','1,-1,1'):
            with self.assertRaises(ValueError):map_options(bad)
        prompt=PreviewConsole({})
        prompt.maps=grid
        with contextlib.redirect_stdout(io.StringIO()):
            results=[r for k in '~map 5\r~map 35\r~map 31\r~map 0\r' if (r:=prompt.key(k))]
        self.assertEqual(results,[('map',5),('map',0)])

    def test_bot_roster_command(self):
        prompt=PreviewConsole({i:[0,0] for i in range(5)})
        prompt.names={3:'Test',31:'Other'}
        with contextlib.redirect_stdout(io.StringIO()):
            actions=[v for k in '~fighter 2 31\r~fighter 0 3\r~fighter 9 3\r~fighter 1 999\r' if (v:=prompt.key(k))]
        self.assertEqual(actions,[])
        self.assertEqual(prompt.live_models,{1:31})

    def test_host_settings(self):
        with tempfile.TemporaryDirectory() as root:
            p=Path(root)/'settings.txt'
            p.write_text('game_speed=121\ntag_cinematic_pause=0\n')
            self.assertEqual(preview_settings(p),dict(game_speed=121,tag_cinematic_pause=0))
            p.write_text('game_speed=201\ntag_cinematic_pause=3\n')
            self.assertEqual(preview_settings(p),{})

    def test_commands(self):
        board = {0:[0,0], 1:[0,0]}
        prompt = PreviewConsole(board)
        prompt.event(b'dual offer seat=2 start=510 ticket=1')
        prompt.event(b'dual offer seat=3 start=721 ticket=2')
        prompt.event(b'dual drop seat=2 frame=850')
        def send(text):
            return [result for key in text if (result := prompt.key(key))]
        with contextlib.redirect_stdout(io.StringIO()) as out:
            preview_scores(b'FFA score frame=556 killer=1 victim=0 kills=1 deaths=1', board)
            self.assertEqual(send('~map 1\r~map 35\r~map 2\r'), [('map',1),('map',2)])
            self.assertEqual(send('~players\r~scores\r~quit\r'), [])
            self.assertEqual(send('~restart\r~stox\bp\rq'), ['restart','stop','stop'])
        self.assertIn('Assigned fighter slots: 4', out.getvalue())
        self.assertIn('Fighter 2   1 kills   0 deaths', out.getvalue())

    def test_bot_fill(self):
        with tempfile.TemporaryDirectory() as root, contextlib.redirect_stdout(io.StringIO()):
            path = Path(root)/'bots.bin'
            prompt = PreviewConsole(dict.fromkeys(range(10)), path)
            def command(text):
                for key in '~'+text+'\r':
                    self.assertIsNone(prompt.key(key))
            self.assertEqual(path.read_bytes(), bytes([3,0,1]))
            command('fill 10')
            command('difficulty hard')
            self.assertEqual(path.read_bytes(), bytes([255,3,2]))
            prompt.event(b'dual offer seat=2 start=10')
            self.assertEqual(path.read_bytes(), bytes([251,3,2]))
            command('fill 4')
            self.assertEqual(prompt.bots,[0,1,5])
            prompt.event(b'dual drop seat=2 frame=60')
            self.assertEqual(prompt.bots,[0,1,5,6])
            command('bots 0')
            command('addbot')
            command('difficulty easy')
            command('bots 11')
            command('fill -1')
            self.assertEqual(path.read_bytes(), bytes([1,0,0]))
            command('removebot')
            self.assertEqual(path.read_bytes(), bytes([0,0,0]))

    def test_waiting_connection(self):
        with tempfile.TemporaryDirectory() as root, contextlib.redirect_stdout(io.StringIO()):
            path = Path(root)/'bots.bin'
            prompt = PreviewConsole(dict.fromkeys(range(10)), path)
            prompt.bot_command('fill 10')
            prompt.event(b'dual offer seat=3 start=400')
            prior = path.read_bytes()
            prompt.event(b'checkpoint periodic refusal: PASS frame=570')
            self.assertEqual(path.read_bytes(),prior)
            prompt.event(b'FFA queue promote order=2 frame=671')
            prompt.event(b'checkpoint periodic refusal: PASS frame=710')
            self.assertEqual(path.read_bytes(),prior[:2]+bytes([129]))
            prompt.expiry=0
            prompt.tick()
            self.assertEqual(path.read_bytes(),prior)
            prompt.event(b'checkpoint periodic refusal: PASS frame=1200')
            self.assertTrue(prompt.melee_only)
            prompt.event(b'checkpoint fresh wire: PUBLISHED serial=2 boundary=1220 tick=1')
            self.assertFalse(prompt.melee_only)
            prompt.event(b'FFA distribution complete frame=1400')
            prompt.event(b'checkpoint periodic refusal: PASS frame=1810')
            self.assertTrue(prompt.melee_only)
            prompt.event(b'dual offer seat=2 start=2000')
            self.assertFalse(prompt.melee_only)
            prompt.event(b'dual drop seat=2 frame=2100')
            self.assertEqual(path.read_bytes(),prior)

    def test_two_bots_blocking_capture(self):
        with contextlib.redirect_stdout(io.StringIO()):
            prompt = PreviewConsole(dict.fromkeys(range(10)))
            prompt.event(b'FFA queue promote order=5 frame=2100')
            prompt.event(b'tagnet: frame 2400, confirmed 2401')
            self.assertTrue(prompt.melee_only)
            prompt.event(b'checkpoint fresh wire: PUBLISHED serial=9 boundary=2420 tick=2')
            self.assertFalse(prompt.melee_only)
            prompt.event(b'tagnet: frame 3000, confirmed 3001')
            self.assertFalse(prompt.melee_only)

    def test_preferences(self):
        with tempfile.TemporaryDirectory() as root:
            path = Path(root)/'settings.txt'
            self.assertEqual(preview_settings(path), {})
            data = 'tag_free_look_x=175\ntag_super_deflect=1\ntag_lockoff=4\nname="test"\ntag_target_stick=-1\n'
            path.write_text(data)
            self.assertEqual(preview_settings(path), {'tag_free_look_x':175,'tag_super_deflect':1})
            self.assertEqual(path.read_text(), data)


if __name__=='__main__':
    unittest.main()
