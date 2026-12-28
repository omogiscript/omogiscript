# All OmogiScript benchmarks against C/C++ in one run. Windows: benchmarks\bench.cmd   (same options)
#   -Quick            1 repetition instead of 3
#   -Reps 5           best of 5
#   -Only fib,map     just these
#   -Cc gcc           compare with gcc/g++ instead of clang/clang++
#   -Oms <path>       the engine to test
#   -AllLanguages     afterwards also run run_bench.ps1 (Rust, Go, Java, .NET, Node, if installed)
param([int]$Reps = 3, [switch]$Quick, [string[]]$Only = @(), [ValidateSet("clang", "gcc")][string]$Cc = "clang",
      [string]$Oms = "", [switch]$AllLanguages)
$ErrorActionPreference = "Stop"
$win = $env:OS -eq "Windows_NT"
$exeExt = if ($win) { ".exe" } else { "" }
$root = Split-Path $PSScriptRoot -Parent
$out = Join-Path $PSScriptRoot "out"
if ($Quick) { $Reps = 1 }
if ($Only.Count -eq 1) { $Only = $Only[0] -split "," }
New-Item -ItemType Directory -Force $out | Out-Null

if (-not $Oms) {
    $Oms = Join-Path $root "bin/Release-windows-x86_64/oms.exe"
    if (-not (Test-Path $Oms)) { $found = Get-Command oms -ErrorAction SilentlyContinue; if ($found) { $Oms = $found.Source } }
}
if (-not (Test-Path $Oms)) { throw "oms not found. Build it, or pass -Oms <path to oms>." }
$Oms = (Resolve-Path $Oms).Path
$cxx = if ($Cc -eq "clang") { "clang++" } else { "g++" }
foreach ($t in $Cc, $cxx) { if (-not (Get-Command $t -ErrorAction SilentlyContinue)) { throw "$t is not on PATH. Install it, or try -Cc gcc / -Cc clang." } }

if ($win) {
    Add-Type @"
using System; using System.Runtime.InteropServices;
public static class Mem {
    [StructLayout(LayoutKind.Sequential)] public struct C { public uint cb, faults; public UIntPtr peak, ws, a, b, c, d, e, f; }
    [DllImport("psapi.dll")] static extern bool GetProcessMemoryInfo(IntPtr h, out C c, uint cb);
    public static double PeakMB(IntPtr h) { C c; if (!GetProcessMemoryInfo(h, out c, (uint)Marshal.SizeOf(typeof(C)))) return -1; return c.peak.ToUInt64() / 1048576.0; }
}
"@
}

Set-Location $out   # fileio writes its temporary file here
function Build($name, $source, [bool]$isCpp) {
    $c = "${name}_c$exeExt"; $o = "${name}_oms$exeExt"
    Remove-Item $c, $o -ErrorAction SilentlyContinue
    $flags = @("-O3", "-march=native")
    if ($isCpp) { & $cxx -std=c++17 @flags "../$name.cpp" -o $c -pthread } else { & $Cc @flags "../$name.c" -o $c -lm }
    if ($LASTEXITCODE) { throw "$cxx/$Cc could not build $name" }
    & $Oms --make -O 3 -o $o "../$name.oms" | Out-Null
    if ($LASTEXITCODE -or -not (Test-Path $o)) { throw "OmogiScript could not build $name" }
}

function Once($exe, $argText) {
    $i = New-Object Diagnostics.ProcessStartInfo (Join-Path $out $exe), $argText
    $i.UseShellExecute = $false; $i.RedirectStandardOutput = $true; $i.WorkingDirectory = $out
    $file = [IO.File]::Create((Join-Path $out "last_output.txt"))
    $w = [Diagnostics.Stopwatch]::StartNew()
    $p = [Diagnostics.Process]::Start($i)
    $handle = $p.Handle
    $p.StandardOutput.BaseStream.CopyTo($file)
    $p.WaitForExit(); $w.Stop(); $file.Close()
    $last = Get-Content (Join-Path $out "last_output.txt") -Tail 1
    $mb = if ($win) { [Mem]::PeakMB($handle) } else { $null }
    $passed = [bool](Select-String -Path (Join-Path $out "last_output.txt") -Pattern "^PASS" -Quiet)
    @{ passed = $passed; ms = $w.Elapsed.TotalMilliseconds; mb = $mb; code = $p.ExitCode; last = "$last".Trim() }
}

$suites = @(
    @{ name = "bench"; title = "Core (vs C)"; cpp = $false; tests = "fib","sieve","nbody","spectral","fannkuch","trees","mandelbrot","matmul","collatz","sort","hash","queens","editdist","crc32" }
    @{ name = "bench_more"; title = "Library and language features (vs C++)"; cpp = $true; tests = "strbuild","strsearch","list","map","virtual","dtor","fnptr","closure","trynothrow","throw","print","fileio" }
    @{ name = "bench_threads"; title = "Threads (vs C++)"; cpp = $true; tests = "spawn","mutex","tnew" }
    @{ name = "bench_extra"; title = "Scaling and allocation (vs C++)"; cpp = $true; tests = "par 1","par 2","par 4","par 8","alloc" }
)

$cpu = if ($win) { (Get-CimInstance Win32_Processor | Select-Object -First 1).Name } else { "unknown" }
$info = [ordered]@{
    date = (Get-Date -Format "yyyy-MM-dd HH:mm"); os = [Environment]::OSVersion.VersionString; cpu = $cpu
    cores = [Environment]::ProcessorCount; compiler = "$(& $Cc --version | Select-Object -First 1)"
    commit = "$(try { git -C $root rev-parse --short HEAD 2>$null } catch { 'unknown' })"; reps = $Reps
}
$info.GetEnumerator() | ForEach-Object { "{0,-9} {1}" -f $_.Key, $_.Value }

$rows = @(); $failed = 0
foreach ($s in $suites) {
    $tests = @($s.tests | Where-Object { -not $Only.Count -or $Only -contains $_ -or $Only -contains ($_ -split " ")[0] })
    if (-not $tests.Count) { continue }
    Build $s.name $s.name $s.cpp
    "`n$($s.title)"
    "{0,-11} {1,9} {2,9} {3,6} {4,8} {5,8}" -f "name", "$Cc ms", "Omogi ms", "ratio", "$Cc MB", "Omogi MB"
    foreach ($t in $tests) {
        $best = @{ c = [double]::MaxValue; o = [double]::MaxValue }
        for ($r = 0; $r -lt $Reps; $r++) {   # alternate, so a slow spell hits both
            $c = Once "$($s.name)_c$exeExt" $t; $o = Once "$($s.name)_oms$exeExt" $t
            $best.c = [math]::Min($best.c, $c.ms); $best.o = [math]::Min($best.o, $o.ms)
        }
        $ok = $c.code -eq 0 -and $o.code -eq 0
        if ($s.name -eq "bench") { $ok = $ok -and $o.passed }   # it checks its own answer
        else { $ok = $ok -and $c.last -eq $o.last }
        $ratio = $best.o / $best.c
        $note = if ($ok) { "" } else { $failed++; "WRONG  $Cc[$($c.code)]: $($c.last)  oms[$($o.code)]: $($o.last)" }
        "{0,-11} {1,9:N0} {2,9:N0} {3,6:N2} {4,8:N1} {5,8:N1} {6}" -f $t, $best.c, $best.o, $ratio, $c.mb, $o.mb, $note
        $rows += [pscustomobject]@{ suite = $s.name; test = $t; c_ms = [math]::Round($best.c, 1); oms_ms = [math]::Round($best.o, 1)
                                    ratio = [math]::Round($ratio, 3); c_mb = $c.mb; oms_mb = $o.mb; ok = $ok }
    }
    $good = @($rows | Where-Object { $_.suite -eq $s.name -and $_.ok })
    if ($good.Count -gt 1) { "{0,-11} {1,26:N2}" -f "geomean", [math]::Exp(($good | ForEach-Object { [math]::Log($_.ratio) } | Measure-Object -Average).Average) }
}

if (-not $rows.Count) { throw "Nothing matched -Only." }
$csv = Join-Path $out "results.csv"
$rows | ForEach-Object { foreach ($k in $info.Keys) { $_ | Add-Member $k $info[$k] }; $_ } | Export-Csv $csv -NoTypeInformation
"`nratio = OmogiScript time / $Cc time (below 1 means OmogiScript was faster). Saved to $csv"
if ($AllLanguages) { Set-Location $root; & (Join-Path $PSScriptRoot "run_bench.ps1") -Engine $Oms -Reps $Reps }
if ($failed) { "$failed test(s) gave a wrong result."; exit 1 }
