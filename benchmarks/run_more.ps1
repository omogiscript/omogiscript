# Runs bench_more and bench_threads against their C++ versions. Run from the repo root:
#   .\benchmarks\run_more.ps1
# Time in ms, best of 3, the two languages run alternately. DIFF = the results do not match.
param([int]$Reps = 3, [string]$Oms = ".\bin\Release-windows-x86_64\oms.exe")

foreach ($p in "bench_more", "bench_threads") {
    clang++ -std=c++17 -O3 -march=native "benchmarks/$p.cpp" -o "${p}_cpp.exe"
    if ($LASTEXITCODE -ne 0) { throw "C++ build of $p failed" }
    & $Oms --make -O 3 -o "${p}_oms.exe" "benchmarks/$p.oms"
    if ($LASTEXITCODE -ne 0) { throw "OmogiScript build of $p failed" }
}

$sets = @{
    bench_more    = "strbuild", "strsearch", "list", "map", "virtual", "dtor", "fnptr", "closure", "trynothrow", "throw", "print", "fileio"
    bench_threads = "spawn", "mutex", "tnew"
}
"{0,-12} {1,8} {2,8} {3,7}" -f "name", "C++", "Omogi", "ratio"
foreach ($p in "bench_more", "bench_threads") {
    foreach ($name in $sets[$p]) {
        $best = @{ cpp = [double]::MaxValue; oms = [double]::MaxValue }
        $last = @{}
        foreach ($i in 1..$Reps) {
            foreach ($lang in "cpp", "oms") {
                # cmd does the redirect: piping a million lines through PowerShell would be what gets timed
                $ms = (Measure-Command { cmd /c ".\${p}_$lang.exe $name > more_out.txt" }).TotalMilliseconds
                $best[$lang] = [math]::Min($best[$lang], $ms)
                $last[$lang] = "exit $LASTEXITCODE " + (Get-Content more_out.txt -Tail 1)
            }
        }
        $note = if ($last.cpp -ne $last.oms -or $last.cpp -notlike "exit 0 RESULT*") { "DIFF  C++: $($last.cpp)  Omogi: $($last.oms)" } else { "" }
        "{0,-12} {1,8:N0} {2,8:N0} {3,7:N2} {4}" -f $name, $best.cpp, $best.oms, ($best.oms / $best.cpp), $note
    }
}

# Startup: average of 50 launches.
"`nstartup, ms per launch"
foreach ($lang in "cpp", "oms") {
    $ms = (Measure-Command { foreach ($i in 1..50) { & ".\bench_more_$lang.exe" empty } }).TotalMilliseconds / 50
    "  {0,-10} {1,8:N1}" -f $lang, $ms
}
$ms = (Measure-Command { foreach ($i in 1..10) { & $Oms benchmarks/bench_more.oms empty | Out-Null } }).TotalMilliseconds / 10
"  {0,-10} {1,8:N1}   (compile + run)" -f "oms JIT", $ms
Remove-Item more_out.txt -ErrorAction SilentlyContinue
