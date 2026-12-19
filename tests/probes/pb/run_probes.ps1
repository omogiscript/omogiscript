# probes/run_probes.ps1
# Runs every probe, then runs the safety lint over them. Run it from the project root:
#   .\probes\run_probes.ps1
#   .\probes\run_probes.ps1 -Oms .\bin\Debug-windows-x86_64\Osengine.exe
# Part 1 runs each probe and prints the engine's output; a nonzero exit code means a failed check or a compile error.
# Part 2 runs `--dry --safety-check --diag-json` on each file (nothing is executed) and counts diagnostic lines.
# The control (sc00) MUST report at least one diagnostic; if it does not, this script's lint call is wrong.
# For the three gotcha probes (tpl01, opt01, lst01) a count of 0 means "--safety-check does not flag it yet".

param(
    [string]$Oms = "c:\dev\omogiscript\bin\Release-windows-x86_64\Osengine.exe",
    [string]$Dir = $PSScriptRoot
)

$run  = @("al01_alias_assign.oms", "mn01_same_named_type.oms", "tpl01_inline_template.oms", "opt01_empty_value.oms", "opt03_string_to_optional.oms", "lst01_list_no_destructor.oms")
# Probes that MUST fail to compile: pass = exit code 1 (not a crash) and the expected message in the output.
$expectErr = @(
    @{ File = "opt02_text_var_rejected.oms";     Text = "Cannot cast text" },
    @{ File = "opt02_text_literal_rejected.oms"; Text = "Cannot cast text" }
)
$lint = @("sc00_control_bounds.oms") + $run + ($expectErr | ForEach-Object { $_.File })

Write-Host "=== Part 1: run ===" -ForegroundColor Cyan
Push-Location $Dir      # probes import their helper modules (al_math.oms, mn_quat.oms) from their own folder
foreach ($f in $run) {
    Write-Host "`n--- $f" -ForegroundColor Yellow
    $out = & $Oms $f 2>&1 | Out-String
    $code = $LASTEXITCODE
    Write-Host $out.TrimEnd()
    if ($code -eq 0) { Write-Host "exit 0" -ForegroundColor Green } else { Write-Host "exit $code" -ForegroundColor Red }
}

foreach ($e in $expectErr) {
    Write-Host "`n--- $($e.File) (must fail to compile)" -ForegroundColor Yellow
    $out = & $Oms $e.File 2>&1 | Out-String
    $code = $LASTEXITCODE
    Write-Host $out.TrimEnd()
    $hit = $out -match [regex]::Escape($e.Text)
    if ($hit -and $code -eq 1) { Write-Host "expected error found, exit 1: PASS" -ForegroundColor Green }
    elseif ($code -ne 0 -and $code -ne 1) { Write-Host "exit $code (crash): FAIL" -ForegroundColor Red }
    else { Write-Host "exit ${code}, expected message found: ${hit} - FAIL" -ForegroundColor Red }
}

Write-Host "`n=== Part 2: --safety-check lint (dry, nothing is executed) ===" -ForegroundColor Cyan
$tmp = Join-Path $env:TEMP "probe_lint.out"
foreach ($f in $lint) {
    $out = & $Oms --dry --safety-check --diag-json -o $tmp $f 2>&1 | Out-String
    $diag = @($out -split "`r?`n" | Where-Object { $_ -match '^\s*\{' })
    $n = $diag.Count
    if ($f -like "sc00*") {
        if ($n -gt 0) { Write-Host ("{0,-34} {1} diagnostic(s)  control OK" -f $f, $n) -ForegroundColor Green }
        else          { Write-Host ("{0,-34} 0 diagnostics   CONTROL FAILED: the lint call is wrong" -f $f) -ForegroundColor Red }
    } elseif ($n -gt 0) {
        Write-Host ("{0,-34} {1} diagnostic(s)" -f $f, $n) -ForegroundColor Yellow
        $diag | ForEach-Object { Write-Host "    $_" }
    } else {
        Write-Host ("{0,-34} 0 diagnostics" -f $f)
    }
}
Pop-Location