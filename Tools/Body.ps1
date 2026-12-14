param([string]$Engine='E:\UE_5.9')
$ErrorActionPreference = 'Stop'
$src = Join-Path $Engine 'Templates/TemplateResources/High/Characters/Content/Mannequins'
$dst = Join-Path $PSScriptRoot '../Content/Characters/Mannequins'
if (!(Test-Path "$src/Anims/Unarmed/ABP_Unarmed.uasset")) { throw "Install UE 5.9 Templates and Feature Packs at $Engine" }
foreach ($sub in 'Meshes','Materials','Textures','Rigs','Anims/Unarmed') {
    foreach ($file in Get-ChildItem "$src/$sub" -Recurse -File -Filter '*.uasset') {
        $target = Join-Path $dst ($file.FullName.Substring($src.Length+1))
        if (!(Test-Path -LiteralPath $target)) {
            [void](New-Item -ItemType Directory -Force -Path (Split-Path $target))
            Copy-Item -LiteralPath $file.FullName -Destination $target
        }
    }
}
$xr = Join-Path $Engine 'Templates/TemplateResources/Standard/XRMannequins/Content'
$hand = Join-Path $PSScriptRoot '../Content/XRMannequins'
if (!(Test-Path "$xr/Meshes/SKM_MannyXR_right.uasset")) { throw 'Missing XR template resources' }
foreach ($file in Get-ChildItem $xr -Recurse -File -Filter '*.uasset') {
    if ($file.Name -match '^(BP_|ABP_)') { continue }
    $target = Join-Path $hand ($file.FullName.Substring($xr.Length+1))
    if (!(Test-Path -LiteralPath $target)) {
        [void](New-Item -ItemType Directory -Force -Path (Split-Path $target))
        Copy-Item -LiteralPath $file.FullName -Destination $target
    }
}
