# Time and peak memory, OmogiScript against clang. Run from the repo root:
#   .\benchmarks\run_extra.ps1
# Best time of 5, the two run alternately. Memory is the peak working set of the process.
param([int]$Reps = 5, [string]$Oms = ".\bin\Release-windows-x86_64\oms.exe")

Add-Type @"
using System; using System.Runtime.InteropServices;
public static class Mem {
    [StructLayout(LayoutKind.Sequential)] public struct C {
        public uint cb, faults; public UIntPtr peak, ws, a, b, c, d, e, f; }
    [DllImport("psapi.dll")] static extern bool GetProcessMemoryInfo(IntPtr h, out C c, uint cb);
    public static double PeakMB(IntPtr h) {
        C c; if (!GetProcessMemoryInfo(h, out c, (uint)Marshal.SizeOf(typeof(C)))) return -1;
        return c.peak.ToUInt64() / 1048576.0; }
}
"@

clang++ -std=c++17 -O3 -march=native benchmarks/bench_extra.cpp -o extra_cpp.exe
if ($LASTEXITCODE) { throw "build failed" }
clang -O3 -march=native benchmarks/bench.c -o bench_c.exe
if ($LASTEXITCODE) { throw "build failed" }
& $Oms --make -O 3 -o extra_oms.exe benchmarks/bench_extra.oms
if ($LASTEXITCODE) { throw "build failed" }
& $Oms --make -O 3 -o bench_oms.exe benchmarks/bench.oms
if ($LASTEXITCODE) { throw "build failed" }

function once($exe, $argText) {
    $i = [Diagnostics.ProcessStartInfo]::new((Resolve-Path $exe).Path, $argText)
    $i.UseShellExecute = $false; $i.RedirectStandardOutput = $true
    $w = [Diagnostics.Stopwatch]::StartNew()
    $p = [Diagnostics.Process]::Start($i)
    $h = $p.Handle
    $out = $p.StandardOutput.ReadToEnd(); $p.WaitForExit(); $w.Stop()
    @{ ms = $w.Elapsed.TotalMilliseconds; mb = [Mem]::PeakMB($h); out = "$($p.ExitCode) $($out.Trim())" }
}

"{0,-11} {1,9} {2,9} {3,6}   {4,8} {5,8}" -f "name", "C ms", "Omogi ms", "ratio", "C MB", "Omogi MB"
function Show-Row($label, $cExe, $oExe, $argText) {
    $c = $o = [double]::MaxValue
    foreach ($i in 1..$Reps) {
        $x = once $cExe $argText; $y = once $oExe $argText
        $c = [math]::Min($c, $x.ms); $o = [math]::Min($o, $y.ms)
    }
    $note = if ($label -like "par*" -or $label -eq "alloc") { if ($x.out -ne $y.out) { "DIFF $($x.out) / $($y.out)" } }
    "{0,-11} {1,9:N0} {2,9:N0} {3,6:N2}   {4,8:N1} {5,8:N1} {6}" -f $label, $c, $o, ($o / $c), $x.mb, $y.mb, $note
}
foreach ($n in 1, 2, 4, 8) { Show-Row "par $n" extra_cpp.exe extra_oms.exe "par $n" }
Show-Row "alloc" extra_cpp.exe extra_oms.exe "alloc"
foreach ($n in "fib","sieve","nbody","spectral","fannkuch","trees","mandelbrot","matmul","collatz","sort","hash","queens","editdist","crc32") {
    Show-Row $n bench_c.exe bench_oms.exe $n
}
