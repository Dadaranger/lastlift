param([Parameter(Mandatory)][string]$PackageDir)
$ErrorActionPreference = 'Stop'
$folder = Get-Item -LiteralPath $PackageDir
$game = Join-Path $folder.FullName 'Windows'
$log = Get-ChildItem "$PackageDir\Evidence" -Filter 'Smoke-*.log' |
    Sort-Object LastWriteTime -Descending | Select-Object -First 1
if (!$log -or $log.LastWriteTime -lt (Get-Item "$game\LastLift\Binaries\Win64\LastLift.exe").LastWriteTime) {
    throw 'Run Dev.ps1 Smoke against this build first'
}
& "$PSScriptRoot\CheckSmoke.ps1" -Log $log.FullName
Add-Type -AssemblyName System.IO.Compression.FileSystem
$zipPath = Join-Path $folder.FullName "LastLift-$($folder.Name)-Win64.zip"
$archive = [IO.Compression.ZipFile]::Open($zipPath,[IO.Compression.ZipArchiveMode]::Create)
try {
    foreach ($file in Get-ChildItem $game -Recurse -File) {
        $name = $file.FullName.Substring($game.Length+1).Replace('\','/')
        if ($name -match '(^|/)Saved/|\.pdb$|^Manifest_DebugFiles_') { continue }
        [void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile($archive,$file.FullName,$name,[IO.Compression.CompressionLevel]::Fastest)
    }
} finally { $archive.Dispose() }
$archive = [IO.Compression.ZipFile]::OpenRead($zipPath)
try {
    foreach ($file in 'LastLift.exe','LastLift/Binaries/Win64/LastLift.exe','PLAY.md','LastLift/Content/Paks/LastLift-Windows.ucas') {
        if (!$archive.GetEntry($file)) { throw "Missing $file" }
    }
} finally { $archive.Dispose() }
$hash = (Get-FileHash -LiteralPath $zipPath).Hash
Set-Content -LiteralPath "$zipPath.sha256" -Encoding ascii -Value "$hash  $([IO.Path]::GetFileName($zipPath))"
Write-Output $zipPath
