param([string]$Task='doctor',[string]$Engine='E:\UE_5.9',[string]$File,[string]$Prompt,[string]$Job,[string]$Provider,[switch]$Import)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
$work="$root\Saved\Studio"
$py="$work\venv\Scripts\python.exe"
$ue="$Engine\Engine\Binaries\Win64\UnrealEditor.exe"
$project="$root\LastLift.uproject"
$blender="$work\Apps\blender-4.5.9-windows-x64\blender.exe"
$keys="$env:LOCALAPPDATA\LastLiftStudio"
function Invoke-StudioPython {
    & $py "$PSScriptRoot\studio\pipeline.py" @args
    if ($LASTEXITCODE) { throw "Studio step failed ($LASTEXITCODE)" }
}
function Start-StudioProcess($app,$arguments,$timeout=360) {
    $p=Start-Process $app -ArgumentList $arguments -WindowStyle Hidden -PassThru
    if (!$p.WaitForExit(1000*$timeout)) {throw "Timeout, inspect PID $($p.Id) before retry"}
    if ($p.ExitCode) {throw "$app exited $($p.ExitCode). Check $work"}
}
if ($Task -in 'localmesh','voice','sfx','stable','gpu') {
    $python="$work\AI\env\Scripts\python.exe"
    if($Task -eq 'sfx'){$python="$work\AI\fx\Scripts\python.exe"}
    if (!(Test-Path $python)) {throw 'Run Tools/InstallLocalAI.ps1 first'}
    $value=if($Task -eq 'localmesh'){(Resolve-Path -LiteralPath $File).Path}else{$Prompt}
    $result = & $python -X utf8 "$PSScriptRoot\studio\local_ai.py" ($Task.ToLowerInvariant()) $value
    if ($LASTEXITCODE) {throw "Local inference failed ($LASTEXITCODE)"}
    $result | Where-Object {$_ -notlike 'RESULT=*'} | ForEach-Object {Write-Host $_}
    if ($Task -eq 'gpu') {return}
    $asset=($result | Where-Object {$_ -like 'RESULT=*'} | Select-Object -Last 1).Substring(7)
    if (!(Test-Path -LiteralPath $asset)) {throw 'No output'}
    if ($Import) {
        if ($Task -eq 'localmesh') { $asset=& $PSCommandPath prepare -File $asset -Engine $Engine }
        & $PSCommandPath import -File $asset -Engine $Engine
    }
    Write-Output $asset
    return
}
if ($Task -in 'prop','effect') {
    if ($Task -eq 'prop') {
        $mesh = & $PSCommandPath mesh -File $File -Engine $Engine
        $asset = & $PSCommandPath prepare -File $mesh -Engine $Engine
    } else {
        $asset = & $PSCommandPath sound -Prompt $Prompt -Engine $Engine
    }
    Write-Host "Local asset: $asset"
    & $PSCommandPath import -File $asset -Engine $Engine
    return
}
if ($Task -in 'Test','Build','Package','Editor','Mcp') {
    & "$PSScriptRoot\Dev.ps1" $Task -Engine $Engine
    return
}
if ($Task -eq 'capture') {
    $dir=(New-Item -ItemType Directory "$work\Runs\$(Get-Date -Format yyyyMMdd-HHmmssfff)").FullName
    $log="$dir\game.log"
    Start-StudioProcess $ue ('"'+$project+'" -game -RenderOffscreen -windowed -ResX=1280 -ResY=720 -LastLiftSmoke -LastLiftCapture -unattended -nosound -NoSplash -NoVSync -ModelContextProtocolPort=8021 -ABSLOG="'+$log+'" -SCREENSHOTSDIR="'+$dir+'"')
    & "$PSScriptRoot\CheckSmoke.ps1" -Log $log
    Invoke-StudioPython review $dir
    return
}
if ($Task -in 'demo','prepare') {
    $inputFile=if ($Task -eq 'demo') {'demo'} else {(Resolve-Path -LiteralPath $File).Path}
    $ext=if ($inputFile -like '*.glb') {'glb'} else {'fbx'}
    $dest="$work\SM_$(Get-Date -Format yyyyMMddHHmmssfff).$ext"
    Start-StudioProcess $blender ('-b --factory-startup --disable-autoexec --python-exit-code 1 --python "'+$PSScriptRoot+'\studio\prepare.py" -- "'+$inputFile+'" "'+$dest+'"')
    if (!(Test-Path $dest)) { throw 'Export failed' }
    Write-Output $dest
    return
}
if ($Task -eq 'import') {
    $src=(Resolve-Path -LiteralPath $File).Path
    if ([IO.Path]::GetExtension($src) -notin '.fbx','.glb','.wav','.png','.jpg','.jpeg') {throw 'Unsupported file'}
    $id='Batch_'+(Get-Date -Format yyyyMMddHHmmssfff)
    $log="$work\$id.log"
    $env:LASTLIFT_INPUT=$src
    $env:LASTLIFT_DEST="/Game/StudioInbox/$id"
    try {
        Start-StudioProcess ($ue -replace 'Editor.exe$','Editor-Cmd.exe') ('"'+$project+'" -run=pythonscript -EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities -script="'+$PSScriptRoot+'\studio\ingest.py" -nullrhi -unattended -nosound -nop4 -ABSLOG="'+$log+'"')
        $ok=Select-String -LiteralPath $log -SimpleMatch -Pattern 'STUDIO_IMPORT_OK'
        if (!$ok) {throw "Check $log"}
        $ok.Line
    } finally { Remove-Item Env:LASTLIFT_INPUT,Env:LASTLIFT_DEST }
    return
}
if ($Task -eq 'doctor') {
    $localPython="$work\AI\env\Scripts\python.exe"
    if(Test-Path $localPython){
        & $localPython -c "import torch; print('PyTorch',torch.__version__,'CUDA',torch.version.cuda,'GPU available',torch.cuda.is_available())"
        foreach($model in 'tsr','tts','moss','stable'){
            "$model weights verified = $(Test-Path "$work\AI\$model\revision.txt")"
        }
    }
    foreach ($item in $ue,$blender,$py,$project) { "$item = $(Test-Path $item)" }
    git lfs version
    & $py -c "import PIL, imageio_ffmpeg; print('Pillow',PIL.__version__, 'FFmpeg',imageio_ffmpeg.get_ffmpeg_version())"
    foreach ($name in 'MESHY','ELEVENLABS') {
        "$name key present = $((Test-Path "$keys\$name.xml") -or [bool][Environment]::GetEnvironmentVariable($name+'_API_KEY'))"
    }
    try { & "$PSScriptRoot\Dev.ps1" Mcp } catch { Write-Warning "MCP offline or wrong project: $_" }
    return
}
if ($Task -eq 'review') { Invoke-StudioPython review $File; return }
if ($Task -eq 'convert') { Invoke-StudioPython convert $File; return }
if ($Task -eq 'mesh' -or $Task -eq 'fetch') { $Provider='meshy' }
if ($Task -eq 'sound') { $Provider='elevenlabs' }
if ($Provider -notin 'meshy','elevenlabs') {throw 'Specify -Provider meshy or elevenlabs for key/probe'}
$Provider=$Provider.ToLowerInvariant()
$path="$keys\$Provider.xml"
if ($Task -eq 'key') {
    New-Item -ItemType Directory -Force $keys | Out-Null
    $value=Read-Host "Enter $Provider API key (Windows DPAPI)" -AsSecureString
    if (!$value.Length) {throw 'Empty key'}
    $value | Export-Clixml -LiteralPath $path
    return
}
$var=$Provider.ToUpperInvariant()+'_API_KEY'
$old=[Environment]::GetEnvironmentVariable($var)
try {
    if (!$old) {
        if (!(Test-Path $path)) { throw "Run .\Tools\Studio.ps1 key -Provider $Provider" }
        $secret=Import-Clixml -LiteralPath $path
        [Environment]::SetEnvironmentVariable($var,[Net.NetworkCredential]::new('', $secret).Password)
    }
    switch($Task) {
        probe { Invoke-StudioPython probe $Provider }
        mesh { Invoke-StudioPython mesh $File }
        fetch { Invoke-StudioPython fetch $Job }
        sound { Invoke-StudioPython sound $Prompt }
        default { throw 'Unknown task' }
    }
} finally { [Environment]::SetEnvironmentVariable($var,$old) }
