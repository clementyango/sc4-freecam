# Validate a diagnostic log from a wide rotation in one city at a fixed zoom.
param([Parameter(Mandatory)][string]$Path)
$ErrorActionPreference = 'Stop'
$scale = $null
$zoom = $null
$nearCollapse = 0
$count = 0
foreach ($line in Get-Content -LiteralPath $Path) {
    if ($line -match 'Unable to refresh|Failed to restore') { throw $line }
    if ($line -match ' Scale (\S+)$') {
        $v = [double]$Matches[1]
        if (-not ($v -gt 0 -and $v -lt [double]::PositiveInfinity)) { throw "Invalid scale in $line" }
        if ($null -eq $scale) { $scale = $v }
        $last = $v
    }
    if ($line -match ' Zoom (\d+) yaw (\S+) pitch ') {
        if ($null -eq $zoom) { $zoom = $Matches[1] }
        if ($zoom -ne $Matches[1]) { throw 'Repeat with a single zoom level.' }
        if ($null -eq $last) { throw 'Missing projection measurement. Enable logging and restart.' }
        if ([Math]::Abs($last - $scale) -gt 0.00001) { throw "Scale changed from $scale to $last at $line" }
        if ([Math]::Abs([Math]::Abs([double]$Matches[2]) - 135) -le 5) { ++$nearCollapse }
        ++$count
        $last = $null
    }
}
if ($count -lt 2 -or !$nearCollapse) { throw 'Rotate past 135 or -135 degrees with logging enabled.' }
"Zoom $zoom held scale $scale across $count updates, including $nearCollapse near +/-135 degrees."
