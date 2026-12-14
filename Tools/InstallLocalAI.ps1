# PowerShell 7. Keeps downloads and GPU libraries outside the UE runtime.
param([string]$Engine='E:\UE_5.9',[switch]$Stable)
$ErrorActionPreference='Stop'
$ProgressPreference='SilentlyContinue'
$root=Split-Path $PSScriptRoot
$base="$root\Saved\Studio"
$ai="$base\AI"
if(!(Test-Path "$base\venv\Scripts\python.exe")){ & "$PSScriptRoot\InstallStudio.ps1" -Engine $Engine }
New-Item -ItemType Directory -Force $ai | Out-Null
function Invoke-LocalStep($program) {
    & $program @args
    if($LASTEXITCODE){throw "Installation failed in $program ($LASTEXITCODE)"}
}
function Get-LocalSource($name,$url,$commit) {
    $dir="$ai\$name"
    if(!(Test-Path "$dir\.git")){
        Invoke-LocalStep git init $dir
        Invoke-LocalStep git -C $dir remote add origin $url
    }
    if(!(Test-Path "$dir\.git\index")){
        if($name -eq 'moss-src') { Invoke-LocalStep git -C $dir sparse-checkout set moss_soundeffect_v2 }
        Invoke-LocalStep git -C $dir fetch --depth 1 --filter=blob:none origin $commit
        Invoke-LocalStep git -C $dir checkout --detach $commit
    }
    if((git -C $dir rev-parse HEAD) -ne $commit){throw "Check version of $dir"}
}
$uv="$base\venv\Scripts\uv.exe"
$python="$ai\env\Scripts\python.exe"
$env:UV_CACHE_DIR="$ai\cache"
$env:UV_PYTHON_INSTALL_DIR="$ai\python"
$env:UV_HTTP_TIMEOUT='900'
if(!(Test-Path $uv)){ Invoke-LocalStep "$base\venv\Scripts\python.exe" -m pip install uv==0.13.15 }
if(!(Test-Path $python)){ Invoke-LocalStep $uv venv --python 3.11 "$ai\env" }
Invoke-LocalStep $uv pip install --python $python torch==2.8.0 torchvision==0.23.0 torchaudio==2.8.0 --index-url https://download.pytorch.org/whl/cu128
Invoke-LocalStep $uv pip install --python $python qwen-tts==0.1.1 diffusers==0.36.0 torchsde==0.2.6 omegaconf==2.3.0 imageio trimesh scikit-image sentencepiece protobuf numpy==2.2.6 huggingface-hub==0.36.0
# MOSS's codec and Qwen's ONNX runtime require different protobuf releases.
$fx="$ai\fx\Scripts\python.exe"
if(!(Test-Path $fx)){ Invoke-LocalStep $uv venv --python 3.11 "$ai\fx" }
Invoke-LocalStep $uv pip install --python $fx torch==2.8.0 torchvision==0.23.0 torchaudio==2.8.0 --index-url https://download.pytorch.org/whl/cu128
Invoke-LocalStep $uv pip install --python $fx diffusers==0.36.0 imageio numpy==2.2.6 huggingface-hub==0.36.0 ftfy descript-audiotools==0.7.2 transformers==4.57.3 accelerate==1.12.0 einops
& "$PSScriptRoot\Studio.ps1" gpu
Invoke-LocalStep $uv pip check --python $python
Invoke-LocalStep $uv pip check --python $fx
if(!(Test-Path "$ai\sox-tools\Library\bin\sox.exe")){
    $url='https://conda.anaconda.org/conda-forge/win-64/micromamba-2.10.0-0.tar.bz2'
    Invoke-WebRequest $url -OutFile "$ai\mm.tar.bz2"
    if((Get-FileHash "$ai\mm.tar.bz2").Hash -ne '6283f25f8142606d86e81a43c7103b5d4f1d5c2027e3f9d7326eff23b33930d8'){
        throw 'micromamba checksum mismatch'
    }
    Invoke-LocalStep tar.exe -xf "$ai\mm.tar.bz2" -C $ai Library/bin/micromamba.exe
    $env:MAMBA_ROOT_PREFIX="$ai\conda"
    Invoke-LocalStep "$ai\Library\bin\micromamba.exe" create --no-rc -y -p "$ai\sox-tools" -c conda-forge 'sox=14.4.2'
}
Invoke-LocalStep "$ai\sox-tools\Library\bin\sox.exe" --version
Get-LocalSource TripoSR https://github.com/VAST-AI-Research/TripoSR.git 107cefdc244c39106fa830359024f6a2f1c78871
Get-LocalSource moss-src https://github.com/OpenMOSS/MOSS-TTS.git 6d24d68d3cb785c9ce8b627e18e1ae83c162c7f0
if(!(Test-Path "$ai\dino.json")){
    Invoke-WebRequest https://huggingface.co/facebook/dino-vitb16/resolve/main/config.json -OutFile "$ai\dino.json"
}
Invoke-LocalStep $python "$PSScriptRoot\studio\compat.py"
Invoke-LocalStep $python "$PSScriptRoot\studio\fetch_public.py" tsr tts moss
if($Stable){ Invoke-LocalStep $python "$PSScriptRoot\studio\fetch_public.py" stable }
