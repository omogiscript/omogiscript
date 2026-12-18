# Runs the probes in this folder with the JIT. POSITIVE probes must print "N passed, 0 failed".
# NEGATIVE probes must fail to compile (non-zero exit, no "passed" line).
param([string]$Engine = ".\bin\Release-windows-x86_64\Osengine.exe")
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$positive = @("p01_char_int","p02_narrow_warns","p06_overload_by_params_still_ok","p07_struct_copy_owning_list","p08_console_core_platform")
$negative = @("p03_narrow_safe_error","p04_narrow_safe_variable_error","p05_return_only_overload")
$failed = 0
foreach ($n in $positive) {
    $out = (& $Engine --execute (Join-Path $here "$n.oms") 2>&1 | ForEach-Object { $_.ToString() } | Out-String -Width 4096)
    if ($LASTEXITCODE -eq 0 -and $out -match "(\d+) passed, 0 failed") { Write-Host ("{0,-40} ok    {1} passed" -f $n, $Matches[1]) }
    else { Write-Host ("{0,-40} FAIL" -f $n); $out.Trim().Split("`n") | Select-Object -First 6 | ForEach-Object { "    $_" }; $failed++ }
}
# p02 must also have warned
$w = (& $Engine --execute (Join-Path $here "p02_narrow_warns.oms") 2>&1 | ForEach-Object { $_.ToString() } | Out-String -Width 4096)
if ($w -match "(?i)does not fit|may lose data") { Write-Host ("{0,-40} ok    warning printed" -f "p02 warning") } else { Write-Host ("{0,-40} FAIL  no narrowing warning" -f "p02 warning"); $failed++ }
foreach ($n in $negative) {
    $out = (& $Engine --execute (Join-Path $here "$n.oms") 2>&1 | ForEach-Object { $_.ToString() } | Out-String -Width 4096)
    if ($LASTEXITCODE -ne 0 -and $out -notmatch "\d+ passed") { Write-Host ("{0,-40} ok    rejected as expected" -f $n) }
    else { Write-Host ("{0,-40} FAIL  compiled or ran" -f $n); $failed++ }
}
Write-Host ""; Write-Host "$failed failed"; exit $failed