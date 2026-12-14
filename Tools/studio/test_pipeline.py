"""Offline contract checks with simulated vendor responses."""
import io
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch
from PIL import Image
import pipeline as p


class PipelineTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        work = patch.object(p, 'WORK', Path(temp.name))
        work.start()
        self.addCleanup(work.stop)

    def test_mesh(self):
        src = p.WORK/'demo.png'
        Image.new('RGB',(16,16)).save(src)
        with patch.object(p,'api',side_effect=[
            b'{"id":"job-1"}',b'{"status":"PENDING"}',
            b'{"status":"SUCCEEDED","output":{"model_urls":{"glb":"https://example.com/demo.glb"}}}'
        ]) as api, patch.object(p.request,'urlopen',return_value=io.BytesIO(b'glTF')), patch.object(p.time,'sleep'):
            p.run('mesh',str(src))
            self.assertTrue(api.call_args_list[0].args[1]['image_url'].startswith('data:image/png;base64,'))
            self.assertEqual(api.call_args.args[0],p.MESH+'tasks/job-1')
            self.assertEqual((p.WORK/'job-1.glb').read_bytes(),b'glTF')

    def test_audio(self):
        with patch.object(p,'api',return_value=b'mp3') as api, patch.object(p,'convert') as convert:
            p.run('sound','lift chime')
            self.assertEqual(api.call_args.args[1],{'text':'lift chime'})
            self.assertEqual(convert.call_args.args[0].read_bytes(),b'mp3')

    def test_failure_no_resubmit(self):
        with patch.object(p,'api',return_value=b'{"status":"FAILED"}') as api:
            with self.assertRaises(SystemExit):
                p.run('fetch','demo')
            api.assert_called_once_with(p.MESH+'tasks/demo')

    def test_bad_frames(self):
        (p.WORK/'game.log').write_text('')
        Image.new('RGB',(16,16)).save(p.WORK/'Dispatch.png')
        with self.assertRaisesRegex(SystemExit,'Dispatch nearly flat, Pickup missing'):
            p.review(p.WORK)

    def test_missing_world(self):
        (p.WORK/'game.log').write_text('LastLift v0.3 round=1')
        frame = Image.new('RGB', (1280,720))
        frame.paste('white', (30,30,200,80))
        directory = p.WORK/'User/Saved/Screenshots/Windows'
        directory.mkdir(parents=True)
        frame.save(directory/'Dispatch00000.png')
        with self.assertRaisesRegex(SystemExit,'Dispatch scenery missing'):
            p.review(p.WORK)

    def test_missing_mission_text(self):
        (p.WORK/'game.log').write_text('LastLift v0.3 round=1')
        frame = Image.new('RGB', (1280,720))
        frame.paste('white', (0,0,1280,400))
        frame.save(p.WORK/'Briefing.png')
        with self.assertRaisesRegex(SystemExit,'mission text missing'):
            p.review(p.WORK)

    def test_rail_frames(self):
        (p.WORK/'game.log').write_text('LastLift v0.3 round=1')
        with self.assertRaisesRegex(SystemExit,'Debrief missing, Skyline missing, Salvage missing, Express missing'):
            p.review(p.WORK)

    def test_contract_frames(self):
        (p.WORK/'game.log').write_text('LastLift v0.2 round=1')
        with self.assertRaisesRegex(SystemExit,'Manifest missing, Cipher missing, Boarding missing, Briefing missing, Emergency missing, Debrief missing'):
            p.review(p.WORK)


if __name__ == '__main__':
    unittest.main()
