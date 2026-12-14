$ErrorActionPreference='Stop'
$runner="$PSScriptRoot\Studio.ps1"
$python="$(Split-Path $PSScriptRoot)\Saved\Studio\AI\env\Scripts\python.exe"
Write-Host '1  Image to GLB (TripoSR)'
Write-Host '2  Speech (Qwen3-TTS)'
Write-Host '3  Sound effect (MOSS)'
Write-Host '4  Sound effect (Stable Audio Open, optional)'
Write-Host '5  GPU check'
Write-Host '6  Install/repair local AI'
Write-Host '7  stable-install (accept license on Hugging Face first)'
$choice=Read-Host 'Enter 1-7, or press Enter to return'
switch ($choice) {
    '1' { $task='localmesh' }
    '2' { $task='voice' }
    '3' { $task='sfx' }
    '4' { $task='stable' }
    '5' { & $runner gpu; return }
    '6' { & "$PSScriptRoot\InstallLocalAI.ps1"; return }
    '7' {
        Write-Host 'https://huggingface.co/stabilityai/stable-audio-open-1.0'
        & $python "$PSScriptRoot\studio\fetch_public.py" stable
        if($LASTEXITCODE){throw 'Stable Audio download failed'}
        return
    }
    default {return}
}
if($task -eq 'localmesh'){
    $path=(Read-Host 'Single object PNG path').Trim().Trim('"')
    if(!$path){return}
    $asset=& $runner $task -File $path
} else {
    $text=Read-Host 'Speech text or sound description'
    if(!$text){return}
    $asset=& $runner $task -Prompt $text
}
Write-Host "Output: $asset"
if((Read-Host 'Import into UE StudioInbox? [y/N]') -eq 'y'){
    if($task -eq 'localmesh'){ $asset=& $runner prepare -File $asset }
    & $runner import -File $asset
}
