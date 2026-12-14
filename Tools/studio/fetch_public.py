"""Resumable, hash-checked downloads for public model files on Windows."""
import hashlib
from concurrent.futures import ThreadPoolExecutor, as_completed
import getpass
import os
from pathlib import Path
import sys
import time
import requests

root = Path(__file__).resolve().parents[2]/"Saved/Studio/AI"
repos = {"tts":"Qwen/Qwen3-TTS-12Hz-0.6B-CustomVoice", "tsr":"stabilityai/TripoSR",
         "moss":"OpenMOSS-Team/MOSS-SoundEffect-v2.0","stable":"stabilityai/stable-audio-open-1.0"}
chunk = 16*1024*1024
revisions = {"tsr":"5b521936b01fbe1890f6f9baed0254ab6351c04a",
             "tts":"85e237c12c027371202489a0ec509ded67b5e4b5",
             "moss":"517659da401f2702565ddafda9379efc7ccfc6ab"}


def fetch(url, path, start, end, size, token=None):
    for retry in range(5):
        try:
            headers = {"Range":f"bytes={start}-{end}"} if size > chunk else {}
            if token:
                headers["Authorization"] = "Bearer "+token
            with requests.get(url, headers=headers, timeout=(20,45), stream=True) as reply:
                reply.raise_for_status()
                if "Range" in headers and reply.headers.get("Content-Range") != f"bytes {start}-{end}/{size}":
                    raise ValueError("Range mismatch")
                data = reply.content
                if len(data) != end-start+1:
                    raise ValueError("Size mismatch")
                with path.open("r+b") as handle:
                    handle.seek(start)
                    handle.write(data)
                return start
        except requests.HTTPError as exc:
            if exc.response.status_code in (401,403):
                raise RuntimeError("Check model license acceptance and Hugging Face read access") from None
            time.sleep(2**retry)
        except (requests.RequestException,ValueError):
            time.sleep(2**retry)
    raise RuntimeError(f"Download failed at {path.name} byte {start}")


def download(model):
    repo = repos[model]
    token = None
    if model == "stable":
        token = os.getenv("HF_TOKEN") or getpass.getpass("Hugging Face read token (not saved): ")
        if not token:
            raise SystemExit("Missing token")
    suffix = "/revision/"+revisions[model] if model in revisions else ""
    r = requests.get(f"https://huggingface.co/api/models/{repo}{suffix}?blobs=true", timeout=60)
    r.raise_for_status()
    meta = r.json()
    dest = root/model
    rev = meta["sha"]
    if model in revisions and rev != revisions[model]:
        raise RuntimeError("Unexpected model revision")
    if token:
        test = f"https://huggingface.co/{repo}/resolve/{rev}/model_index.json"
        with requests.get(test,headers={"Authorization":"Bearer "+token},timeout=40) as check:
            if not check.ok:
                raise SystemExit(f"Hugging Face HTTP {check.status_code}: check read token and model access")
    with ThreadPoolExecutor(max_workers=20) as pool:
        for entry in sorted(meta["siblings"], key=lambda f:(f["rfilename"].startswith("transformer/"),-f["size"])):
            name = entry["rfilename"]
            if model == "stable" and "/" not in name and name != "model_index.json":
                continue
            if not name.endswith((".safetensors",".json",".txt",".yaml",".pth",".ckpt")):
                continue
            path = (dest/name).resolve()
            if not path.is_relative_to(dest.resolve()):
                raise ValueError("Bad path")
            path.parent.mkdir(exist_ok=True,parents=True)
            size = entry["size"]
            sha = entry.get("lfs",{}).get("sha256")
            def valid(p):
                if not p.is_file() or p.stat().st_size != size:
                    return False
                with p.open("rb") as f:
                    if sha:
                        return hashlib.file_digest(f,"sha256").hexdigest()==sha
                    return hashlib.sha1(f"blob {size}\0".encode()+f.read()).hexdigest()==entry["blobId"]
            if valid(path):
                continue
            temp = path.with_name(path.name+"."+rev+".partial")
            marks = temp.with_suffix(".progress")
            previous = path.with_name(path.name+".part")
            if not temp.exists() and previous.exists() and previous.stat().st_size < size:
                previous.rename(temp)
                marks.write_text("".join(f"{i*chunk}\n" for i in range(temp.stat().st_size//chunk)))
            temp.touch()
            marks.touch()
            done = set(marks.read_text().splitlines())
            url = f"https://huggingface.co/{repo}/resolve/{rev}/{name}"
            tasks = [pool.submit(fetch,url,temp,i,min(size,i+chunk)-1,size,token)
                     for i in range(0,size,chunk) if str(i) not in done]
            with marks.open("a") as log:
                for n,task in enumerate(as_completed(tasks),1):
                    print(task.result(),file=log,flush=True)
                    if n%10==0:
                        print(name,n,len(tasks),flush=True)
            if not valid(temp):
                marks.write_text("")
                raise ValueError(f"Hash mismatch: {name}")
            os.replace(temp,path)
            marks.unlink()
            print("Verified", name,flush=True)
    (dest/"revision.txt").write_text(rev)


if __name__ == "__main__":
    for model in sys.argv[1:]:
        download(model)
