# All OmogiScript benchmarks against C/C++ in one run. Windows: benchmarks\bench.cmd   (same options)
#   -Quick            1 repetition instead of 3
#   -Reps 5           best of 5
#   -Only fib,map     just these
#   -Cc gcc           compare with gcc/g++ instead of clang/clang++
#   -Oms <path>       the engine to test
#   -NoLanguages      skip the other languages
# The 14 core tests also run in gcc or clang, Rust, Go, Java, .NET and Node, whichever are installed.
# Reported for every language: run time, peak memory and build time.
param([int]$Reps = 3, [switch]$Quick, [string[]]$Only = @(), [ValidateSet("clang", "gcc")][string]$Cc = "clang",
      [string]$Oms = "", [switch]$NoLanguages)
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
function Has($n) { [bool](Get-Command $n -ErrorAction SilentlyContinue) }
function Lang($name, $exe, $pre, $build) { @{ name = $name; exe = $exe; pre = $pre; build = $build } }
function Exe($n) { Join-Path $out "$n$exeExt" }

# Builds one language. Returns the best build time in ms, $null if there is nothing to build, -1 if it failed.
function Time-Build($lang) {
    if (-not $lang.build) { return $null }
    $ErrorActionPreference = "Continue"   # Windows PowerShell treats a compiler warning on stderr as fatal otherwise
    $tool = $lang.build[0]; $toolArgs = @($lang.build | Select-Object -Skip 1)
    $best = [double]::MaxValue
    for ($r = 0; $r -lt $Reps; $r++) {
        # Remove the last result, or a compiler may report it "up to date" and do nothing.
        if ($lang.exe.StartsWith($out)) { Remove-Item $lang.exe -ErrorAction SilentlyContinue }
        if ($lang.name -eq "go") {   # Go caches builds: compile a copy that differs by a comment
            (Get-Content (Join-Path $PSScriptRoot "bench.go")) + "// $([guid]::NewGuid())" | Set-Content (Join-Path $out "bench_go_src.go")
        }
        if ($lang.name -eq "dotnet") {
            Remove-Item (Join-Path $PSScriptRoot "dotnet/obj"), (Join-Path $PSScriptRoot "dotnet/bin") -Recurse -Force -ErrorAction SilentlyContinue
        }
        $w = [Diagnostics.Stopwatch]::StartNew()
        & $tool @toolArgs *> (Join-Path $out "build.log")
        $w.Stop()
        if ($LASTEXITCODE) { Get-Content (Join-Path $out "build.log") | Out-Host; return -1 }
        $best = [math]::Min($best, $w.Elapsed.TotalMilliseconds)
    }
    $best
}

function Get-Languages($name, [bool]$isCpp) {
    $src = Join-Path $PSScriptRoot $name
    if ($isCpp) { $l = @(Lang $Cc (Exe "${name}_c") @() @($cxx, "-std=c++17", "-O3", "-march=native", "$src.cpp", "-o", (Exe "${name}_c"), "-pthread")) }
    else        { $l = @(Lang $Cc (Exe "${name}_c") @() @($Cc, "-O3", "-march=native", "$src.c", "-o", (Exe "${name}_c"), "-lm")) }
    $l += Lang "oms" (Exe "${name}_oms") @() @($Oms, "--make", "-O", "3", "-o", (Exe "${name}_oms"), "$src.oms")
    if ($name -ne "bench" -or $NoLanguages) { return $l }
    $other = if ($Cc -eq "clang") { "gcc" } else { "clang" }
    if (Has $other) { $l += Lang $other (Exe "bench_$other") @() @($other, "-O3", "-march=native", "$src.c", "-o", (Exe "bench_$other"), "-lm") }
    if (Has rustc) { $l += Lang "rust" (Exe "bench_rust") @() @("rustc", "-C", "opt-level=3", "-C", "target-cpu=native", "-C", "codegen-units=1", "-o", (Exe "bench_rust"), "$src.rs") }
    if (Has go) { $l += Lang "go" (Exe "bench_go") @() @("go", "build", "-o", (Exe "bench_go"), (Join-Path $out "bench_go_src.go")) }
    if ((Has javac) -and (Has java)) {
        $l += Lang "java" (Get-Command java).Source @("-cp", "java_out", "Bench") @("javac", "-d", (Join-Path $out "java_out"), (Join-Path $PSScriptRoot "Bench.java"))
    }
    if (Has dotnet) {
        $major = ((& dotnet --version) -split "\.")[0]
        $l += Lang "dotnet" (Get-Command dotnet).Source @("dotnet_out/bench_dotnet.dll") @("dotnet", "build", (Join-Path $PSScriptRoot "dotnet/bench.csproj"),
            "-c", "Release", "-o", (Join-Path $out "dotnet_out"), "-p:TargetFramework=net$major.0", "--nologo")
    }
    if (Has node) { $l += Lang "node" (Get-Command node).Source @((Join-Path $PSScriptRoot "bench.js")) $null }
    $l
}

# Same answer as the C program? Numbers may differ in the last printed digit.
function Same-Output($got, $want) {
    $g = @($got); $w = @($want)
    if ($g.Count -ne $w.Count) { return $false }
    for ($i = 0; $i -lt $w.Count; $i++) {
        if ($g[$i].Trim() -eq $w[$i].Trim()) { continue }
        $a = 0.0; $b = 0.0; $inv = [Globalization.CultureInfo]::InvariantCulture
        if ([double]::TryParse($g[$i], "Float", $inv, [ref]$a) -and [double]::TryParse($w[$i], "Float", $inv, [ref]$b) -and [math]::Abs($a - $b) -le 5e-9) { continue }
        return $false
    }
    $true
}

# Runs one program. Keeps the time, peak memory and output.
function Once($lang, $test) {
    $argText = (@($lang.pre | ForEach-Object { "`"$_`"" }) + $test) -join " "
    $i = New-Object Diagnostics.ProcessStartInfo $lang.exe, $argText
    if (-not $win -and (Test-Path /usr/bin/time)) { $i = New-Object Diagnostics.ProcessStartInfo "/usr/bin/time", "-o mem.txt -f %M `"$($lang.exe)`" $argText" }
    $i.UseShellExecute = $false; $i.RedirectStandardOutput = $true; $i.WorkingDirectory = $out
    $file = [IO.File]::Create((Join-Path $out "last_output.txt"))
    $w = [Diagnostics.Stopwatch]::StartNew()
    $p = [Diagnostics.Process]::Start($i)
    $handle = $p.Handle
    $p.StandardOutput.BaseStream.CopyTo($file)
    $p.WaitForExit(); $w.Stop(); $file.Close()
    $all = @(Get-Content (Join-Path $out "last_output.txt") -Tail 20)
    $last = $all | Select-Object -Last 1
    $mb = if ($win) { [Mem]::PeakMB($handle) } elseif (Test-Path /usr/bin/time) { [double](Get-Content (Join-Path $out "mem.txt") -Tail 1) / 1024 } else { $null }
    $passed = [bool](Select-String -Path (Join-Path $out "last_output.txt") -Pattern "^PASS" -Quiet)
    @{ all = $all; passed = $passed; ms = $w.Elapsed.TotalMilliseconds; mb = $mb; code = $p.ExitCode; last = "$last".Trim() }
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

function Table($title, $langs, $rows, $format) {
    "`n$title"
    "{0,-11}" -f "name" + (($langs | ForEach-Object { "{0,9}" -f $_.name }) -join "")
    foreach ($r in $rows) { "{0,-11}" -f $r.label + (($r.values | ForEach-Object { if ($null -eq $_) { "{0,9}" -f "-" } else { "{0,9:$format}" -f $_ } }) -join "") }
}

$rows = @(); $failed = 0
foreach ($s in $suites) {
    $tests = @($s.tests | Where-Object { -not $Only.Count -or $Only -contains $_ -or $Only -contains ($_ -split " ")[0] })
    if (-not $tests.Count) { continue }
    "`n=== $($s.title) ==="
    $langs = @(); $buildValues = @()
    foreach ($l in (Get-Languages $s.name $s.cpp)) {
        $b = Time-Build $l
        if ($null -ne $b -and $b -lt 0) {   # -1: the build failed ($null means there is nothing to build)
            if ($l.name -eq "oms" -or $l.name -eq $Cc) { throw "$($l.name) could not build $($s.name)" }
            "$($l.name): build failed, skipped"; $failed++; continue
        }
        $langs += $l; $buildValues += $b
        if ($null -ne $b) { $rows += [pscustomobject]@{ suite = $s.name; test = "(build)"; lang = $l.name; ms = [math]::Round($b, 1); vs_c = $null; mb = $null; ok = $true } }
    }
    $timeRows = @(); $memRows = @(); $ratios = @{}; $wrong = @()
    foreach ($t in $tests) {
        $best = @{}; $last = @{}
        for ($r = 0; $r -lt $Reps; $r++) {   # one language after another, then again, so a slow spell hits all
            foreach ($l in $langs) {
                $x = Once $l $t; $last[$l.name] = $x
                if (-not $best.ContainsKey($l.name)) { $best[$l.name] = $x.ms } else { $best[$l.name] = [math]::Min($best[$l.name], $x.ms) }
            }
        }
        $ref = $last[$Cc]
        foreach ($l in $langs) {
            $x = $last[$l.name]
            $ok = $x.code -eq 0
            if ($s.name -ne "bench") { $ok = $ok -and $x.last -eq $ref.last }
            elseif ($l.name -eq "oms") { $ok = $ok -and $x.passed }        # it checks its own answer
            elseif ($l.name -ne $Cc) { $ok = $ok -and (Same-Output $x.all $ref.all) }
            $ratio = $best[$l.name] / $best[$Cc]
            if ($ok) { $ratios[$l.name] += @([math]::Log($ratio)) } else { $failed++; $wrong += "WRONG  $t in $($l.name) [exit $($x.code)]: $($x.last)" }
            $rows += [pscustomobject]@{ suite = $s.name; test = $t; lang = $l.name; ms = [math]::Round($best[$l.name], 1); vs_c = [math]::Round($ratio, 3); mb = $x.mb; ok = $ok }
        }
        $timeRows += @{ label = $t; values = @($langs | ForEach-Object { $best[$_.name] }) }
        $memRows += @{ label = $t; values = @($langs | ForEach-Object { $last[$_.name].mb }) }
        Write-Host "  $t done"
    }
    Table "Run time (ms)" $langs $timeRows "N0"
    $gm = @($langs | ForEach-Object { if ($ratios.ContainsKey($_.name)) { [math]::Exp(($ratios[$_.name] | Measure-Object -Average).Average) } else { $null } })
    "{0,-11}" -f "vs $Cc" + (($gm | ForEach-Object { if ($null -eq $_) { "{0,9}" -f "-" } else { "{0,9:N2}" -f $_ } }) -join "") + "   (geomean, lower is faster)"
    Table "Peak memory (MB)" $langs $memRows "N1"
    Table "Build time (ms)" $langs @(@{ label = $s.name; values = $buildValues }) "N0"
    $wrong
}

if (-not $rows.Count) { throw "Nothing matched -Only." }
$csv = Join-Path $out "results.csv"
$rows | ForEach-Object { foreach ($k in $info.Keys) { $_ | Add-Member $k $info[$k] }; $_ } | Export-Csv $csv -NoTypeInformation
"`nSaved to $csv"
if ($failed) { "$failed result(s) were wrong or failed to build."; exit 1 }
