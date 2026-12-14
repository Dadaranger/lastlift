param([Parameter(Mandatory)][string]$Log)
$ErrorActionPreference = 'Stop'
$lines = Get-Content -LiteralPath $Log
if (!($lines -match 'LastLift smoke PASS') -or ($lines -match 'LastLift smoke FAIL|Fatal error:|: Error:')) {
    throw "Missing clean completion in $Log"
}
if (@($lines -match 'LastLift v0\.[1234] .* shot\z').Count -ne 2) { throw 'Expected two shots during the first trip' }
if (($lines -match 'LastLift v0\.[234] round=') -and @($lines -match 'LastLift v0\.[234] .* cipher\z').Count -ne 1) { throw 'Expected one cipher download' }
if (($lines -match 'LastLift v0\.[34] round=') -and (@($lines -match 'LastLift v0\.[34] .* express\z').Count -ne 1 -or @($lines -match 'LastLift v0\.[34] .* cache\z').Count -ne 2)) { throw 'Expected two caches and one express exit' }
if (!($lines -match 'LastLift animated body ABP_Unarmed_C') -or ($lines -match 'Material with missing usage flag.*SKM_Manny_Simple')) {
    throw "Missing animated body or incompatible surface in $Log"
}
if (!($lines -match 'LastLift XR hand bones=[1-9]\d* span=[1-9]') -or ($lines -match 'Material with missing usage flag.*MannyXR')) {
    throw "Missing first-person hand or incompatible material in $Log"
}
$pattern = 'LastLift v0\.[1234] round=(\d+) attempt=(\d+) rookie=(\d) scared=(\d) B=(\d) t=([\d.]+) (\w+)'
$start = @{}
$report = foreach ($line in $lines) {
    if ($line -notmatch $pattern) { continue }
    $id = "$($Matches[1])-$($Matches[2])"
    $mode = "$($Matches[3])$($Matches[4])$($Matches[5])"
    $t = [double]::Parse($Matches[6],[Globalization.CultureInfo]::InvariantCulture)
    switch ($Matches[7]) {
        'press' { $start[$id] = $t }
        'cancel' { $start.Remove($id) }
        'acquired' {
            if (!$start.ContainsKey($id)) { throw "Unmatched acquisition $id" }
            [pscustomobject]@{Attempt=$id; Mode=$mode; Seconds=[Math]::Round($t-$start[$id],4)}
            $start.Remove($id)
        }
    }
}
if ($report.Count -ne 16) { throw 'Expected 15 deliveries and one timeout trial' }
if ($PSVersionTable.PSVersion.Major -lt 6) {
    $report | Export-Csv -NoTypeInformation -LiteralPath "$Log.csv"
} else {
    $report | Export-Csv -LiteralPath "$Log.csv"
}
$trials = $report[0..14]
foreach ($mode in '000','100','010','110','111') {
    if (@($trials | Where-Object Mode -eq $mode).Count -ne 3) { throw "Missing trials for $mode" }
}
$a = @($trials | Where-Object Mode -eq '110')
$b = @($trials | Where-Object Mode -eq '111')
for ($i=0; $i -lt 3; $i++) {
    $diff = [Math]::Round([Math]::Abs($a[$i].Seconds-$b[$i].Seconds),4)
    Write-Output "Trial $($i+1) A=$($a[$i].Seconds) B=$($b[$i].Seconds) delta=$diff"
    if ($diff -gt .05) { throw "A/B mismatch in $Log" }
}
Write-Output "Smoke passed. Evidence: $Log.csv"
