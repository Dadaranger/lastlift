"""Build a local compatibility copy of the pinned TripoSR for Windows wheels."""
from pathlib import Path
import shutil

root = Path(__file__).resolve().parents[2]/"Saved/Studio/AI"
dst = root/"compat/tsr"
shutil.copytree(root/"TripoSR/tsr", dst, dirs_exist_ok=True)

def edit(file, before, after):
    path = dst/file
    src = path.read_text(encoding="utf8")
    if before not in src:
        raise ValueError("Unexpected upstream revision: "+file)
    path.write_text(src.replace(before,after),encoding="utf8")

edit("models/isosurface.py", "from torchmcubes import marching_cubes", """
def marching_cubes(tensor, level):
    from skimage.measure import marching_cubes as extract
    v, f, _, _ = extract(tensor.float().cpu().numpy(), level)
    return torch.from_numpy(v[:, ::-1].copy()), torch.from_numpy(f.copy()).long()
""")
edit("utils.py", "import rembg", "")
edit("utils.py", "image = rembg.remove", "import rembg\n        image = rembg.remove")
edit("models/tokenizers/image.py", "from huggingface_hub import hf_hub_download",
     "from pathlib import Path\ndef hf_hub_download(**kwargs):\n    return str(Path(__file__).resolve().parents[4] / 'dino.json')")
