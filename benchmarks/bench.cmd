<# :
@echo off
set "BENCH_SELF=%~f0"
set "BENCH_DIR=%~dp0"
powershell -NoProfile -ExecutionPolicy Bypass -Command "& ([scriptblock]::Create((Get-Content -Raw -LiteralPath $env:BENCH_SELF))) %*"
exit /b %errorlevel%
#>
# All OmogiScript benchmarks against C/C++ in one run. Windows: benchmarks\bench.cmd
#   -Quick            1 repetition instead of 3
#   -Reps 5           best of 5
#   -Only fib,map     just these
#   -Cc gcc           compare with gcc/g++ instead of clang/clang++
#   -Oms <path>       the engine to test
#   -NoLanguages      skip the other languages (also -SkipLangs)
#   -Langs go,rust    which of rust,go,zig,java,dotnet,node to run
#   -SkipAot -SkipC -SkipOs   skip OmogiScript AOT, the C/C++ reference, or all of OmogiScript
#   -TimeoutSec 300   limit for each run
# Every test runs in C, C++, Rust, Go and Zig. The 14 core tests also run in the other C compiler, Java, .NET and Node, whichever are installed.
# Reported for every language: run time, peak memory and build time.
param([int]$Reps = 3, [switch]$Quick, [string[]]$Only = @(), [ValidateSet("clang", "gcc")][string]$Cc = "clang",
      [string]$Oms = "", [Alias("SkipLangs")][switch]$NoLanguages,
      [Alias("Langs")][string[]]$PickLangs = @("rust", "go", "zig", "java", "dotnet", "node"), [switch]$SkipAot, [switch]$SkipC, [switch]$SkipOs,
      [int]$TimeoutSec = 300)
$here = $env:BENCH_DIR.TrimEnd("\")
$ErrorActionPreference = "Stop"
$win = $env:OS -eq "Windows_NT"
$exeExt = if ($win) { ".exe" } else { "" }
$root = Split-Path $here -Parent
$out = Join-Path $here "out"
if ($Quick) { $Reps = 1 }
if ($Only.Count -eq 1) { $Only = $Only[0] -split "," }
$PickLangs = @($PickLangs | ForEach-Object { $_ -split "," } | Where-Object { $_ })
$machine = [Environment]::MachineName
New-Item -ItemType Directory -Force $out | Out-Null

if (-not $SkipOs) {
if (-not $Oms) {
    $Oms = Join-Path $root "bin/Release-windows-x86_64/oms.exe"
    if (-not (Test-Path $Oms)) { $found = Get-Command oms -ErrorAction SilentlyContinue; if ($found) { $Oms = $found.Source } }
}
if (-not (Test-Path $Oms)) { throw "oms not found. Build it, or pass -Oms <path to oms>." }
$Oms = (Resolve-Path $Oms).Path
}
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
            (Get-Content (Join-Path $here "bench.go")) + "// $([guid]::NewGuid())" | Set-Content (Join-Path $out "bench_go_src.go")
        }
        if ($lang.name -eq "dotnet") {
            Remove-Item (Join-Path $here "dotnet/obj"), (Join-Path $here "dotnet/bin") -Recurse -Force -ErrorAction SilentlyContinue
        }
        $w = [Diagnostics.Stopwatch]::StartNew()
        if ($lang.name -eq "dotnet") {   # restore for the same framework the build uses (avoids NETSDK1005)
            $major = ((& dotnet --version) -split "\.")[0]
            & dotnet restore (Join-Path $here "dotnet/bench.csproj") "-p:TargetFramework=net$major.0" --nologo *> (Join-Path $out "restore.log")
        }
        & $tool @toolArgs *> (Join-Path $out "build.log")
        $w.Stop()
        if ($LASTEXITCODE) { Get-Content (Join-Path $out "build.log") | Out-Host; return -1 }
        $best = [math]::Min($best, $w.Elapsed.TotalMilliseconds)
    }
    $best
}

function Get-Languages($name, [bool]$isCpp) {
    $src = Join-Path $here "bench"
    $l = @(Lang $Cc (Exe "${name}_c") @() @($Cc, "-O3", "-march=native", "$src.c", "-o", (Exe "${name}_c"), "-lm", "-pthread"))
    $l += Lang "cpp" (Exe "${name}_cpp") @() @($cxx, "-std=c++17", "-O3", "-march=native", "$src.cpp", "-o", (Exe "${name}_cpp"), "-pthread")
    if ($SkipC) { $l = @() }
    if (-not $SkipOs) {
        if (-not $SkipAot) { $l += Lang "oms" (Exe "${name}_oms") @() @($Oms, "--make", "-O", "3", "-o", (Exe "${name}_oms"), "$src.oms") }
        $l += Lang "jit" $Oms @("$src.oms") $null
    }
    if ((Has rustc) -and -not $NoLanguages -and $PickLangs -contains "rust") { $l += Lang "rust" (Exe "${name}_rust") @() @("rustc", "-C", "opt-level=3", "-C", "target-cpu=native", "-C", "codegen-units=1", "-o", (Exe "${name}_rust"), "$src.rs") }
    if ((Has go) -and -not $NoLanguages -and $PickLangs -contains "go") { $l += Lang "go" (Exe "bench_go") @() @("go", "build", "-o", (Exe "bench_go"), (Join-Path $out "bench_go_src.go")) }
    if ((Has zig) -and -not $NoLanguages -and $PickLangs -contains "zig") { $l += Lang "zig" (Exe "${name}_zig") @() @("zig", "build-exe", "-O", "ReleaseFast", "-mcpu=native", "-lc", "-femit-bin=$(Exe "${name}_zig")", "$src.zig") }
    if ($isCpp -or $NoLanguages) { return $l }
    $other = if ($Cc -eq "clang") { "gcc" } else { "clang" }
    if (Has $other) { $l += Lang $other (Exe "bench_$other") @() @($other, "-O3", "-march=native", "$src.c", "-o", (Exe "bench_$other"), "-lm", "-pthread") }
    if ((Has javac) -and (Has java)) {
        $l += Lang "java" (Get-Command java).Source @("-cp", "java_out", "Bench") @("javac", "-d", (Join-Path $out "java_out"), (Join-Path $here "Bench.java"))
    }
    if (Has dotnet) {
        $major = ((& dotnet --version) -split "\.")[0]
        $l += Lang "dotnet" (Get-Command dotnet).Source @("dotnet_out/bench_dotnet.dll") @("dotnet", "build", (Join-Path $here "dotnet/bench.csproj"),
            "-c", "Release", "-o", (Join-Path $out "dotnet_out"), "-p:TargetFramework=net$major.0", "--no-restore", "--nologo")
    }
    if (Has node) { $l += Lang "node" (Get-Command node).Source @((Join-Path $here "bench.js")) $null }
    $l | Where-Object { $_.name -notin "rust","go","zig","java","dotnet","node" -or $PickLangs -contains $_.name }
}

# last "<key> ... <number>" in the engine's OMOGISCRIPT_TIMINGS output, or $null
function Get-Timing([string]$text, [string]$key) {
    $m = [regex]::Matches($text, $key + '\D{0,5}([0-9]+(?:\.[0-9]+)?)')
    if ($m.Count) { [double]::Parse($m[$m.Count - 1].Groups[1].Value, [Globalization.CultureInfo]::InvariantCulture) }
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
    $i.UseShellExecute = $false; $i.RedirectStandardOutput = $true; $i.RedirectStandardError = $true; $i.WorkingDirectory = $out
    if ($lang.name -eq "jit") { $i.EnvironmentVariables["OMOGISCRIPT_TIMINGS"] = "1" }
    $file = [IO.File]::Create((Join-Path $out "last_output.txt"))
    $w = [Diagnostics.Stopwatch]::StartNew()
    $p = [Diagnostics.Process]::Start($i)
    $handle = $p.Handle
    $copy = $p.StandardOutput.BaseStream.CopyToAsync($file)
    $errTask = $p.StandardError.ReadToEndAsync()
    $timedOut = -not $p.WaitForExit($TimeoutSec * 1000)
    if ($timedOut) { if ($win) { & taskkill /T /F /PID $p.Id *> $null } else { $p.Kill($true) } }
    $p.WaitForExit(); $w.Stop(); $copy.Wait(); $file.Close()
    $text = $errTask.Result
    if ($lang.name -eq "jit") { $text += Get-Content (Join-Path $out "last_output.txt") -Raw }
    $all = @(Get-Content (Join-Path $out "last_output.txt") -Tail 20)
    $last = $all | Select-Object -Last 1
    $mb = if ($win) { [Mem]::PeakMB($handle) } elseif ((Test-Path /usr/bin/time) -and -not $timedOut) { [double](Get-Content (Join-Path $out "mem.txt") -Tail 1) / 1024 } else { $null }
    $passed = [bool](Select-String -Path (Join-Path $out "last_output.txt") -Pattern "^PASS" -Quiet)
    $code = if ($timedOut) { "TIMEOUT" } else { $p.ExitCode }
    $x = @{ all = $all; passed = $passed; ms = $w.Elapsed.TotalMilliseconds; mb = $mb; code = $code; last = "$last".Trim(); total = $null; comp = $null; gen = $null }
    if ($lang.name -eq "jit") {   # time = the engine's own run_ms; total = whole process
        $x.total = $x.ms; $run = Get-Timing $text "run_ms"
        if ($null -ne $run) { $x.ms = $run }
        $x.comp = Get-Timing $text "compile_total_ms"; $x.gen = Get-Timing $text "codegen_ms"
    }
    $x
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
    $timeRows = @(); $memRows = @(); $ratios = @{}; $wrong = @(); $jitRows = @()
    if (-not $SkipOs) {   # compile only
        $w = [Diagnostics.Stopwatch]::StartNew()
        & $Oms --dry (Join-Path $here "bench.oms") *> (Join-Path $out "dry.log")
        $w.Stop()
        if ($LASTEXITCODE -eq 0) {
            "oms --dry (compile only): {0:N0} ms" -f $w.Elapsed.TotalMilliseconds
            $rows += [pscustomobject]@{ suite = $s.name; test = "(dry)"; lang = "oms"; ms = [math]::Round($w.Elapsed.TotalMilliseconds, 1); vs_c = $null; mb = $null; ok = $true }
        }
    }
    foreach ($t in $tests) {
        $best = @{}; $last = @{}; $jit = @{}
        for ($r = 0; $r -lt $Reps; $r++) {   # one language after another, then again, so a slow spell hits all
            foreach ($l in $langs) {
                if ($last[$l.name].code -eq "TIMEOUT") { continue }
                $x = Once $l $t; $last[$l.name] = $x
                foreach ($k in "total", "comp", "gen") { if ($null -ne $x[$k] -and ($null -eq $jit[$k] -or $x[$k] -lt $jit[$k])) { $jit[$k] = $x[$k] } }
                if (-not $best.ContainsKey($l.name)) { $best[$l.name] = $x.ms } else { $best[$l.name] = [math]::Min($best[$l.name], $x.ms) }
            }
        }
        $ref = if ($last[$Cc]) { $last[$Cc] } else { $last["cpp"] }
        foreach ($l in $langs) {
            $x = $last[$l.name]
            if (-not $x) { continue }
            $ok = $x.code -eq 0
            if ($s.cpp) { if ($ref) { $ok = $ok -and $x.last -eq $ref.last } }
            elseif ($l.name -in "oms", "jit") { $ok = $ok -and $x.passed }        # it checks its own answer
            elseif ($l.name -ne $Cc -and $ref) { $ok = $ok -and (Same-Output $x.all $ref.all) }
            $ratio = if ($last[$Cc] -and $last[$Cc].code -eq 0) { $best[$l.name] / $best[$Cc] } else { $null }
            if ($ok) { if ($ratio) { $ratios[$l.name] += @([math]::Log($ratio)) } } else { $failed++; $wrong += "WRONG  $t in $($l.name) [exit $($x.code)]: $($x.last)" }
            $rows += [pscustomobject]@{ suite = $s.name; test = $t; lang = $l.name; ms = [math]::Round($best[$l.name], 1); vs_c = $(if ($ratio) { [math]::Round($ratio, 3) }); mb = $x.mb; ok = $ok }
            if ($l.name -eq "jit") {
                $rows[-1] | Add-Member jit_total_ms $jit.total; $rows[-1] | Add-Member jit_compile_ms $jit.comp; $rows[-1] | Add-Member jit_codegen_ms $jit.gen
                $jitRows += @{ label = $t; values = @($jit.total, $jit.comp, $jit.gen) }
            }
        }
        $timeRows += @{ label = $t; values = @($langs | ForEach-Object { $best[$_.name] }) }
        $memRows += @{ label = $t; values = @($langs | ForEach-Object { if ($last[$_.name]) { $last[$_.name].mb } else { $null } }) }
        Write-Host "  $t done"
    }
    Table "Run time (ms)" $langs $timeRows "N0"
    $gm = @($langs | ForEach-Object { if ($ratios.ContainsKey($_.name)) { [math]::Exp(($ratios[$_.name] | Measure-Object -Average).Average) } else { $null } })
    "{0,-11}" -f "vs $Cc" + (($gm | ForEach-Object { if ($null -eq $_) { "{0,9}" -f "-" } else { "{0,9:N2}" -f $_ } }) -join "") + "   (geomean, lower is faster)"
    if ($jitRows.Count) { Table "JIT detail (ms)" @(@{ name = "total" }, @{ name = "compile" }, @{ name = "codegen" }) $jitRows "N0" }
    Table "Peak memory (MB)" $langs $memRows "N1"
    Table "Build time (ms)" $langs @(@{ label = $s.name; values = $buildValues }) "N0"
    $wrong
}

if (-not $rows.Count) { throw "Nothing matched -Only." }
$csv = Join-Path $out "results.csv"
$cols = "suite","test","lang","ms","vs_c","mb","ok","jit_total_ms","jit_compile_ms","jit_codegen_ms"
$all = @($rows | ForEach-Object { foreach ($k in $info.Keys) { $_ | Add-Member $k $info[$k] }; $_ } | Select-Object ($cols + @($info.Keys)))
$all | Export-Csv $csv -NoTypeInformation
$sets = @{
    results = @($all | Where-Object { $_.test -ne "(build)" -and $_.lang -in "oms","jit" })
    langs   = @($all | Where-Object { $_.test -ne "(build)" -and $_.lang -notin "oms","jit" })
    build   = @($all | Where-Object { $_.test -in "(build)","(dry)" })
}
foreach ($k in $sets.Keys) { if ($sets[$k].Count) { $sets[$k] | Export-Csv (Join-Path $out "bench_${k}_$machine.csv") -NoTypeInformation } }
"`nSaved to $csv"
if ($failed) { "$failed result(s) were wrong or failed to build."; exit 1 }
