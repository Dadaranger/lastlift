# Summarise a LastLift game log into one row per round for the blind test sheet (docs/08-Playtest.md).
# Usage: .\Tools\PlaytestLog.ps1 -Log <LastLift.log> [-Player 01] [-Out <file.csv>]
param(
    [Parameter(Mandatory)][string]$Log,
    [string]$Player = '',
    [string]$Out = ''
)
$ErrorActionPreference = 'Stop'
$pattern = 'LastLift v0\.\d+ round=(\d+) attempt=(\d+) rookie=(\d) scared=(\d) B=(\d) t=([\d.]+) (\w+)'
$culture = [Globalization.CultureInfo]::InvariantCulture
$rounds = [ordered]@{}
foreach ($line in Get-Content -LiteralPath $Log) {
    if ($line -notmatch $pattern) { continue }
    $id = $Matches[1]
    $t = [double]::Parse($Matches[6], $culture)
    $kind = $Matches[7]
    if (!$rounds.Contains($id)) {
        $rounds[$id] = [ordered]@{
            Round = [int]$id; Mode = ''; Version = ''; Presses = 0; Cancels = 0; Misses = 0
            GrabSeconds = ''; Outcome = 'abandoned'; EndSeconds = ''; Caches = 0
            Supplies = 0; Cipher = 0; Express = 0; Shots = 0; Pressed = $null
        }
    }
    $r = $rounds[$id]
    $rookie = if ($Matches[3] -eq '1') { 'rookie' } else { 'skilled' }
    $scared = if ($Matches[4] -eq '1') { 'scared' } else { 'calm' }
    $r.Mode = "$rookie-$scared"
    $r.Version = if ($Matches[5] -eq '1') { 'B' } else { 'A' }
    switch ($kind) {
        'press'    { $r.Presses++; $r.Pressed = $t }
        'cancel'   { $r.Cancels++; $r.Pressed = $null }
        'miss'     { $r.Misses++ }
        'acquired' { if ($null -ne $r.Pressed) { $r.GrabSeconds = [Math]::Round($t - $r.Pressed, 3) } }
        'cache'    { $r.Caches++ }
        'supplies' { $r.Supplies++ }
        'cipher'   { $r.Cipher++ }
        'express'  { $r.Express++ }
        'shot'     { $r.Shots++ }
        { $_ -in 'won','timeout','oxygen' } { $r.Outcome = $_; $r.EndSeconds = [Math]::Round($t, 2) }
    }
}
if (!$rounds.Count) { throw "No LastLift round events found in $Log" }
$rows = foreach ($r in $rounds.Values) {
    $r.Remove('Pressed')
    $row = [pscustomobject]$r
    if ($Player) { $row | Add-Member -NotePropertyName Player -NotePropertyValue $Player -PassThru } else { $row }
}
$rows | Format-Table -AutoSize | Out-String -Width 200 | Write-Output
# The blind test runs rookie-scared only. Flag rounds the host may have set up wrongly.
$off = @($rows | Where-Object { $_.Mode -ne 'rookie-scared' -and $_.Presses -gt 0 })
if ($off.Count) { Write-Warning "Rounds not in rookie-scared mode: $(($off.Round) -join ', '). Treat them as practice or setup errors." }
if ($Out) {
    if ($PSVersionTable.PSVersion.Major -lt 6) {
        $rows | Export-Csv -NoTypeInformation -Encoding UTF8 -LiteralPath $Out
    } else {
        $rows | Export-Csv -Encoding utf8BOM -LiteralPath $Out
    }
    Write-Output "Saved $Out"
}
