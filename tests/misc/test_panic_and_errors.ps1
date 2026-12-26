# Checks behaviour that only shows from outside the process.
#   powershell -File tests/misc/test_panic_and_errors.ps1 -Oms path\to\oms.exe
param([string]$Oms = "oms")
$dir = Join-Path $env:TEMP ("oms-check-" + [guid]::NewGuid())
New-Item -ItemType Directory $dir | Out-Null
$failed = 0
function Check($ok, $name) { if ($ok) { "ok   $name" } else { "FAIL $name"; $script:failed++ } }

Set-Content "$dir\panic.oms" 'module Core = import "standard/1/Core.oms";
function main() => int { Core.panic("boom"); return 0; }'
$out = (& $Oms "$dir\panic.oms" 2>&1 | Out-String)
Check (($LASTEXITCODE -eq 1) -and ($out -match "panic: boom")) "panic prints its message and exits 1"

Set-Content "$dir\range.oms" 'module L = import "standard/1/List.oms";
function main() => int { let xs: L.List<int>; for (i in 0..<xs.size()) { } return 0; }'
$out = (& $Oms "$dir\range.oms" 2>&1 | Out-String)
Check (($out -match "size") -and ($out -notmatch "__re")) "a bad range bound does not mention internal names"

Set-Content "$dir\bad.oms" 'function hello(n: Nope) => void { }
function main() => int { hello(1); return 0; }'
& $Oms --make -o "$dir\bad.exe" "$dir\bad.oms" *> $null
Check (($LASTEXITCODE -ne 0) -and -not (Test-Path "$dir\bad.exe")) "a failed build writes no output"

Remove-Item -Recurse -Force $dir
exit $failed
