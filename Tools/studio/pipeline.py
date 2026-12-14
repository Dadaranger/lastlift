"""Local review and explicit cloud operations. No retries of billable requests."""
import base64
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import time
from urllib import request, error
from urllib.parse import urlsplit
from uuid import uuid4

import imageio_ffmpeg
from PIL import Image, ImageDraw, ImageStat

ROOT = Path(__file__).resolve().parents[2]
WORK = ROOT / 'Saved/Studio'
MESH = 'https://api.meshy.ai/openapi/v2/'
AUDIO = 'https://api.elevenlabs.io/'
VIEWS = 'Dispatch Pickup Return Service Cache Body Focus Pulse PilotMiss Manifest Cipher Boarding'.split()


def review(folder):
    log = (folder/'game.log').read_text(encoding='utf8', errors='replace')
    views = VIEWS[:9]
    current = 'LastLift v0.3 round=' in log or 'LastLift v0.4 round=' in log
    if current or 'LastLift v0.2 round=' in log or 'Tracing Screenshot "Manifest' in log:
        views += VIEWS[9:]
    current = 'LastLift v0.3 round=' in log or 'LastLift v0.4 round=' in log
    if current or 'LastLift v0.2 round=' in log:
        views += ['Briefing','Emergency','Debrief']
    if current:
        views += ['Skyline','Salvage','Express']
    sheet = Image.new('RGB', (1200, 250*((len(views)+2)//3)))
    draw = ImageDraw.Draw(sheet)
    issues, stats = [], {}
    for i, name in enumerate(views):
        saved = folder / (name+'.png')
        if not saved.exists():
            files = [ROOT/'Saved/Screenshots/WindowsEditor'/(stem+'.png')
                     for stem in re.findall(r'Tracing Screenshot "('+name+r'\d+)"', log)]
            packaged = folder/'User/Saved/Screenshots/Windows'
            if packaged.is_dir():
                files = list(packaged.glob(name+'[0-9]*.png'))
            files = [p for p in files if p.is_file()]
            if not files:
                issues.append(name+' missing')
                continue
            shutil.copy2(max(files, key=lambda p: p.stat().st_mtime), saved)
        with Image.open(saved) as im:
            gray = im.convert('L')
            stat = ImageStat.Stat(gray)
            stats[name] = [im.size, round(stat.mean[0], 2), round(stat.stddev[0], 2)]
            if gray.getextrema()[1] - gray.getextrema()[0] < 12 or stat.stddev[0] < 2:
                issues.append(name+' nearly flat')
            if current and name in ('Briefing', 'Dispatch', 'Skyline'):
                # Exclude UI panels. Text and crosshairs can mask an empty world.
                world = gray.resize((1280,720)).crop((340,100,960,340))
                if ImageStat.Stat(world).mean[0] < 15:
                    issues.append(name+' scenery missing or too dark')
            # Check text contrast in the mission card, not just overall scene detail.
            if current and name == 'Briefing' and im.size == (1280, 720):
                card = gray.crop((50, 536, 590, 617))
                if sum(card.histogram()[160:]) < 100:
                    issues.append('Briefing mission text missing or unreadable')
            x, y = i%3 * 400, i//3 * 250
            sheet.paste(im.convert('RGB').resize((400,225)), (x,y))
            draw.text((x+6,y+229), name, fill='white')
    sheet.save(folder/'review.jpg', quality=91)
    (folder/'review.json').write_text(json.dumps(dict(frames=stats, issues=issues), indent=2))
    print(folder/'review.jpg')
    if issues:
        raise SystemExit(', '.join(issues))


class NoRedirect(request.HTTPRedirectHandler):
    def redirect_request(self, *args):
        return None


def api(url, body=None):
    mesh = url.startswith(MESH)
    key = os.environ['MESHY_API_KEY' if mesh else 'ELEVENLABS_API_KEY']
    headers = {'Authorization':'Bearer '+key} if mesh else {'xi-api-key':key}
    headers['Content-Type'] = 'application/json'
    req = request.Request(url, None if body is None else json.dumps(body).encode(), headers)
    with request.build_opener(NoRedirect).open(req, timeout=120) as res:
        return res.read()


def convert(source):
    out = source.with_suffix('.wav')
    subprocess.run([imageio_ffmpeg.get_ffmpeg_exe(), '-v','error','-n','-i',str(source),
                    '-ar','48000','-ac','1','-c:a','pcm_s16le',str(out)], check=True)
    print(out)


def mesh_job(job):
    if not re.fullmatch('[a-zA-Z0-9_-]{1,128}', job):
        raise SystemExit('Invalid task id')
    out = WORK / (job+'.glb')
    for _ in range(120):
        task = json.loads(api(MESH+'tasks/'+job))
        status = task['status']
        if status == 'SUCCEEDED':
            url = task['output']['model_urls']['glb']
            if urlsplit(url).scheme != 'https':
                raise SystemExit('Expected HTTPS')
            partial = WORK / (job+'.'+uuid4().hex+'.part')
            with request.urlopen(url, timeout=180) as res, partial.open('xb') as f:
                if res.read(4) != b'glTF':
                    raise SystemExit('Invalid GLB. Resume with fetch -Job '+job)
                f.write(b'glTF')
                shutil.copyfileobj(res, f)
            partial.rename(out)
            print(out)
            return
        if status not in ('PENDING','IN_PROGRESS','QUEUED','PROCESSING'):
            raise SystemExit(status)
        time.sleep(10)
    raise SystemExit('Timeout. Resume with fetch -Job '+job)


def run(task, arg=''):
    if task == 'review':
        review(Path(arg))
    elif task == 'mesh':
        path = Path(arg)
        with Image.open(path) as im:
            mime = Image.MIME[im.format]
            if mime not in ('image/png','image/jpeg','image/webp'):
                raise SystemExit('Expected PNG, JPEG or WebP')
        data = base64.b64encode(path.read_bytes()).decode()
        reply = json.loads(api(MESH+'image-to-3d', {'image_url':f'data:{mime};base64,{data}'}))
        job = reply.get('id') or reply.get('result') or reply.get('task_id')
        if not isinstance(job, str):
            raise SystemExit('Check Meshy task history before resubmitting')
        print('Meshy task:',job,file=sys.stderr,flush=True)
        with (WORK/'jobs.txt').open('a',encoding='utf8') as history:
            history.write(job+'\n')
        mesh_job(job)
    elif task == 'fetch':
        mesh_job(arg)
    elif task == 'sound':
        if not arg.strip():
            raise SystemExit('Missing prompt')
        mp3 = WORK / ('FX_'+uuid4().hex[:12]+'.mp3')
        mp3.write_bytes(api(AUDIO+'v1/sound-generation?output_format=mp3_44100_128', {'text':arg}))
        convert(mp3)
    elif task == 'convert':
        convert(Path(arg))
    elif task == 'probe':
        api(MESH+'tasks?page_size=1' if arg=='meshy' else AUDIO+'v2/voices?page_size=1')
        print(arg,'read access OK')
    else:
        raise SystemExit('Unknown operation')


if __name__ == '__main__':
    try:
        run(*sys.argv[1:])
    except error.HTTPError as exc:
        raise SystemExit(f'HTTP {exc.code}. Check permissions, credits and job history before retrying.')
    except error.URLError:
        raise SystemExit('Network error. Check job history before retrying.')

