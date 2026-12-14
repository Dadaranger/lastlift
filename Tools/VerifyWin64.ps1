param([Parameter(Mandatory)][string]$PackageDir)
$ErrorActionPreference='Stop'
$archive=(Resolve-Path -LiteralPath $PackageDir).Path
$bin=(Resolve-Path -LiteralPath "$archive\Windows\LastLift\Binaries\Win64\LastLift.exe").Path
$python=(Resolve-Path -LiteralPath "$PSScriptRoot\..\Saved\Studio\venv\Scripts\python.exe").Path
$dir=(New-Item -ItemType Directory "$archive\Evidence\Render-$(Get-Date -Format yyyyMMdd-HHmmssfff)").FullName
$log="$dir\game.log"
$arguments="-RenderOffscreen -windowed -ResX=1280 -ResY=720 -LastLiftSmoke -LastLiftCapture -unattended -nosound -NoSplash -NoVSync -ABSLOG=`"$log`" -UserDir=`"$dir\User`" -SCREENSHOTSDIR=`"$dir`""
$game=Start-Process $bin -ArgumentList $arguments -WindowStyle Hidden -PassThru
if (!$game.WaitForExit(360000)) { throw "Timeout. Inspect PID $($game.Id) and $log" }
if ($game.ExitCode) { throw "Game exited with $($game.ExitCode). Inspect $log" }
& "$PSScriptRoot\CheckSmoke.ps1" -Log $log
& $python "$PSScriptRoot\studio\pipeline.py" review $dir
if ($LASTEXITCODE) { throw "Review failed. Check $dir\review.json" }
