param([string]$Engine='E:\UE_5.9')
$ErrorActionPreference='Stop'
$ProgressPreference='SilentlyContinue'
$root=Split-Path $PSScriptRoot
$work="$root\Saved\Studio"
$apps=(New-Item -ItemType Directory -Force "$work\Apps").FullName
$name='blender-4.5.9-windows-x64'
if (!(Test-Path "$apps\$name\blender.exe")) {
    $zip="$apps\$name.zip"
    if (!(Test-Path $zip)) {
        Invoke-WebRequest "https://download.blender.org/release/Blender4.5/$name.zip" -OutFile $zip -TimeoutSec 600
    }
    if ((Get-FileHash $zip).Hash -ne '41DA973B9BF95BB312CBEFF4D1982FEB13259B43C821686B9BAFEA4DFE5477CF') {
        throw "Invalid checksum. Inspect $zip"
    }
    tar.exe -xf $zip -C $apps
    if ($LASTEXITCODE) { throw 'Blender extraction failed' }
}
$python="$work\venv\Scripts\python.exe"
if (!(Test-Path $python)) {
    & "$Engine\Engine\Binaries\ThirdParty\Python3\3.13\Win64\python.exe" -m venv "$work\venv"
    if ($LASTEXITCODE) {throw 'venv failed'}
}
& $python -m pip install --disable-pip-version-check --only-binary=:all: pillow==13.0.0 imageio-ffmpeg==0.8.2 pyyaml==6.0.4
if ($LASTEXITCODE) { throw 'Dependency installation failed' }
if (!(Test-Path "$root\.codex\config.toml")) {
    New-Item -ItemType Directory -Force "$root\.codex" | Out-Null
    @'
[mcp_servers.unreal-mcp]
url = "http://127.0.0.1:8000/mcp"
startup_timeout_sec = 10
tool_timeout_sec = 120
'@ | Set-Content "$root\.codex\config.toml" -Encoding ascii
}
& "$PSScriptRoot\Studio.ps1" doctor -Engine $Engine
