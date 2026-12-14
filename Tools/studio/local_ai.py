"""One job per process. No network or paid fallback during generation."""
import argparse
import os
from pathlib import Path
import sys
import uuid

AI = Path(__file__).resolve().parents[2] / "Saved/Studio/AI"
os.environ.update(HF_HUB_OFFLINE="1", TRANSFORMERS_OFFLINE="1", HF_HUB_DISABLE_TELEMETRY="1",
                  HF_HOME=str(AI/"hf"), TORCH_COMPILE_DISABLE="1")
import numpy as np
import torch


def mesh(source, dest):
    from PIL import Image
    sys.path.insert(0, str(AI/"compat"))
    from tsr.system import TSR
    from tsr.utils import resize_foreground
    im = Image.open(source).convert("RGBA")
    if not im.getbbox():
        raise ValueError("Empty image")
    im = resize_foreground(im, 0.85)
    bg = Image.new("RGB", im.size, (128, 128, 128))
    bg.paste(im, mask=im.getchannel("A"))
    model = TSR.from_pretrained(str(AI/"tsr"), "config.yaml", "model.ckpt").to("cuda").eval()
    model.renderer.set_chunk_size(8192)
    codes = model([bg], device="cuda")
    obj = model.extract_mesh(codes, True, resolution=160)[0]
    if obj.is_empty or not np.isfinite(obj.vertices).all():
        raise ValueError("Invalid mesh")
    obj.fix_normals()
    obj.export(str(dest))
    print("Triangles", len(obj.faces))


def audio(wave, rate, dest):
    import soundfile as sf
    from scipy.signal import resample_poly
    import math
    if isinstance(wave, torch.Tensor):
        wave = wave.detach().float().cpu().numpy()
    wave = np.asarray(wave).squeeze()
    if wave.ndim == 2:
        wave = wave.mean(axis=int(wave.shape[0] > wave.shape[1]))
    if wave.ndim != 1 or not np.isfinite(wave).all() or np.max(np.abs(wave)) < 1e-5:
        raise ValueError("Invalid or silent output")
    d = math.gcd(48000, rate)
    wave = resample_poly(wave, 48000//d, rate//d)
    wave *= 0.9/np.max(np.abs(wave))
    sf.write(str(dest), wave, 48000, subtype="PCM_16")
    print("Duration", round(len(wave)/48000, 2))


def speech(text, dest):
    sox = AI/"sox-tools/Library/bin"
    if (sox/"sox.exe").exists():
        os.environ["PATH"] = str(sox) + os.pathsep + os.environ["PATH"]
    from qwen_tts import Qwen3TTSModel
    model = Qwen3TTSModel.from_pretrained(str(AI/"tts"), device_map="cuda:0",
                                        dtype=torch.bfloat16, attn_implementation="sdpa")
    waves, rate = model.generate_custom_voice(text=text, language="Auto", speaker="Vivian")
    audio(waves[0], rate, dest)


def stable(text, dest):
    if not (AI/"stable/revision.txt").is_file():
        raise RuntimeError("Accept the official license then use Studio.cmd > A > stable-install")
    from diffusers import StableAudioPipeline
    model = StableAudioPipeline.from_pretrained(str(AI/"stable"), torch_dtype=torch.float16)
    model.enable_model_cpu_offload()
    wave = model(prompt=text, audio_end_in_s=5, num_inference_steps=60).audios[0]
    audio(wave, model.vae.sampling_rate, dest)


@torch.inference_mode()
def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("task", choices=["localmesh","voice","sfx","stable","gpu"])
    parser.add_argument("value", nargs="?", default="")
    args = parser.parse_args()
    print(torch.__version__, torch.cuda.get_device_name(), torch.cuda.get_device_capability())
    torch.ones(16, device="cuda").sum().item()
    if args.task == "gpu":
        return
    if not args.value.strip():
        parser.error("Specify -File for localmesh or -Prompt for audio")
    job = uuid.uuid4().hex[:12]
    output = AI/"outputs"
    output.mkdir(exist_ok=True)
    dest = output / (args.task+"_"+job+(".glb" if args.task=="localmesh" else ".wav"))
    {"localmesh":mesh,"voice":speech,"stable":stable,"sfx":moss}[args.task](args.value, dest)
    print("Peak allocated MiB", torch.cuda.max_memory_allocated()//1048576)
    print("RESULT="+str(dest))


def moss(text, dest):
    sys.path.insert(0, str(AI/"moss-src"))
    from moss_soundeffect_v2 import MossSoundEffectPipeline
    # Stage the text encoder, denoiser and decoder separately on a 16 GB GPU.
    pipe = MossSoundEffectPipeline.from_pretrained(str(AI/"moss"), device="cpu",
                                                  torch_dtype=torch.bfloat16)
    pipe.engine.device = "cuda"
    pipe.engine.vram_management_enabled = True
    result = pipe(prompt=text, seconds=5, num_inference_steps=50, return_dict=True)
    audio(result.audios, result.sample_rate, dest)


if __name__ == "__main__":
    main()
