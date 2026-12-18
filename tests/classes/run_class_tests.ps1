# Runs every cNN_*.oms in this folder, one line per file.
# Usage: .\run_class_tests.ps1 [path\to\Osengine.exe]
param([string]$Engine = 'c:\dev\omogiscript\bin\Release-windows-x86_64\Osengine.exe')

$here  = Split-Path -Parent $MyInvocation.MyCommand.Path
$files = @(Get-ChildItem -LiteralPath $here -File |
           Where-Object { $_.Name -match '^c\d+.*\.oms$' } | Sort-Object Name)

if ($files.Count -eq 0) { "No test files found in $here"; exit 1 }

$failed = 0
foreach ($f in $files) {
    $out   = & $Engine --execute $f.FullName 2>&1 | Out-String
    $code  = $LASTEXITCODE
    $lines = @($out -split "`r?`n")
    $bad   = @($lines | Where-Object { $_ -match '^FAIL|error' })
    $sum   = @($lines | Where-Object { $_ -match 'passed' })

    if ($code -eq 0 -and $bad.Count -eq 0 -and $sum.Count -gt 0) {
        '{0,-28} ok    {1}' -f $f.Name, ($sum -join '')
    } else {
        $failed++
        '{0,-28} FAIL  (exit {1})' -f $f.Name, $code
        if ($sum.Count -eq 0) { '    no "N passed" summary line, so the test may not have run' }
        $bad | Select-Object -First 6 | ForEach-Object { '    ' + $_ }
    }
}

"`n$($files.Count) files, $failed failed"
if ($failed) { exit 1 }