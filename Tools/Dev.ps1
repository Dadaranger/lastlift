param(
    [ValidateSet('Test','Build','Editor','Mcp','Package','Smoke')]
    [string]$Task = 'Test',
    [string]$Engine,
    [string]$PackageDir
)
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
$project = Join-Path $root 'LastLift.uproject'
$version = (Get-Content $project -Raw | ConvertFrom-Json).EngineAssociation

if ($Task -eq 'Test') {
    $finder = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
    $vs = & $finder -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if (!$vs) { throw 'MSVC x64 build tools not found' }
    $out = New-Item -ItemType Directory -Force "$root\Intermediate\RoundTests"
    Push-Location $out.FullName
    try {
        $env:LASTLIFT_VC = "$vs\VC\Auxiliary\Build\vcvars64.bat"
        & cmd.exe /d /c 'call "%LASTLIFT_VC%" && cl /nologo /std:c++17 /EHsc /W4 ..\..\Tests\RoundTests.cpp /Fe:RoundTests.exe && RoundTests.exe'
        if ($LASTEXITCODE) { throw "Round tests failed ($LASTEXITCODE)" }
        Write-Output 'Round tests passed'
    } finally { Pop-Location }
    return
}
if ($Task -eq 'Mcp') {
    $body = '{"jsonrpc":"2.0","id":1,"method":"initialize","params":{"protocolVersion":"2025-06-18","capabilities":{},"clientInfo":{"name":"LastLiftCheck","version":"0.1"}}}'
    $reply = Invoke-WebRequest 'http://127.0.0.1:8000/mcp' -Method Post -ContentType 'application/json' -Headers @{Accept='application/json, text/event-stream'} -Body $body -TimeoutSec 10 -UseBasicParsing
    $result = ($reply.Content | ConvertFrom-Json).result
    $instance = $result._meta.'com.epicgames.unrealengine/instance'
    if ($result.serverInfo.name -ne 'unreal-mcp' -or !$instance.projectFile -or
        [IO.Path]::GetFullPath($instance.projectFile) -ne $project) { throw 'MCP project mismatch' }
    $headers = @{Accept='application/json, text/event-stream'; 'MCP-Protocol-Version'=$result.protocolVersion}
    $session = $reply.Headers['Mcp-Session-Id']
    if ($session) { $headers['Mcp-Session-Id'] = [string]($session -join '') }
    $request = @{Uri='http://127.0.0.1:8000/mcp'; Method='Post'; Headers=$headers; ContentType='application/json'; TimeoutSec=15; UseBasicParsing=$true}
    Invoke-WebRequest @request -Body '{"jsonrpc":"2.0","method":"notifications/initialized"}' | Out-Null
    $tools = (Invoke-WebRequest @request -Body '{"jsonrpc":"2.0","id":2,"method":"tools/list"}').Content | ConvertFrom-Json
    if (!$tools.result.tools) { throw 'No editor tools returned' }
    Write-Output "$($instance.projectName) UE $($instance.engineVersion) tools: $($tools.result.tools.name -join ', ')"
    return
}
if ($Task -eq 'Smoke') {
    if (!$PackageDir) { throw 'Set -PackageDir to the archive directory containing Windows' }
    $exe = (Resolve-Path "$PackageDir\Windows\LastLift\Binaries\Win64\LastLift.exe").Path
    $logs = New-Item -ItemType Directory -Force "$PackageDir\Evidence"
    $log = Join-Path $logs.FullName "Smoke-$(Get-Date -Format yyyyMMdd-HHmmssfff).log"
    $argsGame = "-LastLiftSmoke -nullrhi -nosound -unattended -NoSplash -NoVSync -ABSLOG=`"$log`""
    $game = Start-Process $exe -ArgumentList $argsGame -WindowStyle Hidden -PassThru
    if (!$game.WaitForExit(240000)) {
        if (!$game.HasExited) { $game.Kill() }
        throw "Smoke test timeout. Inspect $log"
    }
    if ($game.ExitCode -ne 0) { throw "Game failed ($($game.ExitCode)). Inspect $log" }
    & "$PSScriptRoot\CheckSmoke.ps1" -Log $log
    return
}
if (!$Engine) {
    $Engine = Get-ItemPropertyValue "HKLM:\SOFTWARE\EpicGames\Unreal Engine\$version" -Name InstalledDirectory -ErrorAction SilentlyContinue
    if (!$Engine -and (Test-Path "$env:ProgramData\Epic\UnrealEngineLauncher\LauncherInstalled.dat")) {
        $list = Get-Content "$env:ProgramData\Epic\UnrealEngineLauncher\LauncherInstalled.dat" -Raw | ConvertFrom-Json
        $Engine = ($list.InstallationList | Where-Object AppName -eq "UE_$version").InstallLocation
    }
    if (!$Engine) {
        $manifest = Get-ChildItem "$env:ProgramData\Epic\EpicGamesLauncher\Data\Manifests" -Filter '*.item' |
            ForEach-Object { Get-Content $_.FullName -Raw | ConvertFrom-Json } |
            Where-Object { $_.AppName -eq "UE_$version" -and !$_.bIsIncompleteInstall } |
            Select-Object -First 1
        $Engine = $manifest.InstallLocation
    }
    if (!$Engine) { throw "Cannot locate UE $version. Supply -Engine with its installation directory." }
}
$info = Get-Content "$Engine\Engine\Build\Build.version" -Raw | ConvertFrom-Json
if ("$($info.MajorVersion).$($info.MinorVersion)" -ne $version) { throw "Expected UE $version" }
if ($Task -in 'Build','Package','Editor','Mcp') { & "$PSScriptRoot\Body.ps1" -Engine $Engine }
if ($Task -in 'Build','Package') {
    & "$PSCommandPath" Test
    & "$Engine\Engine\Build\BatchFiles\Build.bat" LastLiftEditor Win64 Development "-Project=$project" -WaitMutex
    if ($LASTEXITCODE) { throw "UE build failed ($LASTEXITCODE)" }
    if ($Task -eq 'Package') {
        if (!$PackageDir) { $PackageDir = "$root\Builds\v0.4-$(Get-Date -Format yyyyMMdd-HHmmss)" }
        if (Test-Path $PackageDir) { throw "Refusing to overwrite $PackageDir" }
        $archive = (New-Item -ItemType Directory -Path $PackageDir).FullName
        & "$Engine\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun "-project=$project" -noP4 -unattended -platform=Win64 -clientconfig=Development -build -cook -map=/Engine/Maps/Entry -stage -pak -archive "-archivedirectory=$archive" -prereqs -utf8output
        if ($LASTEXITCODE) { throw "Packaging failed ($LASTEXITCODE)" }
        if (!(Test-Path "$archive\Windows\LastLift.exe")) { throw 'Missing game launcher' }
        Copy-Item "$root\docs\PLAY.md" "$archive\Windows\PLAY.md"
        & "$PSCommandPath" Smoke -PackageDir $archive
        & "$PSScriptRoot\Bundle.ps1" -PackageDir $archive
        Write-Output "Validated archive: $archive"
    }
} else {
    Start-Process "$Engine\Engine\Binaries\Win64\UnrealEditor.exe" -ArgumentList ('"' + $project + '"')
}
