#!/usr/bin/env bash
# All OmogiScript benchmarks against C/C++ in one run (Linux). Usage: ./benchmarks/bench.sh [options]
#   --quick          1 repetition instead of 3
#   --reps N         best of N
#   --only fib,map   just these
#   --cc gcc         compare with gcc/g++ instead of clang/clang++
#   --oms PATH       the engine to test
# Peak memory is shown if GNU time (/usr/bin/time) is installed.
set -euo pipefail
export LC_ALL=C
here=$(cd "$(dirname "$0")" && pwd); root=$(dirname "$here"); out=$here/out
reps=3; only=""; cc=""; oms=""
while [ $# -gt 0 ]; do
    case $1 in
        --quick) reps=1 ;;
        --reps) reps=$2; shift ;;
        --only) only=",$2,"; shift ;;
        --cc) cc=$2; shift ;;
        --oms) oms=$(realpath "$2"); shift ;;
        *) sed -n '2,8p' "$0"; exit 1 ;;
    esac
    shift
done
[ -n "$oms" ] || { [ -x "$root/bin/linux/oms" ] && oms=$root/bin/linux/oms; } || oms=$(command -v oms || true)
[ -x "$oms" ] || { echo "oms not found. Build it, or pass --oms PATH."; exit 1; }
[ -n "$cc" ] || { command -v clang >/dev/null && cc=clang || cc=gcc; }
case $cc in clang*) cxx=${cc/clang/clang++} ;; gcc*) cxx=${cc/gcc/g++} ;; *) echo "--cc must be clang or gcc"; exit 1 ;; esac
command -v "$cc" >/dev/null && command -v "$cxx" >/dev/null || { echo "need $cc and $cxx on PATH"; exit 1; }
mkdir -p "$out"; cd "$out"

cpu=$(sed -n 's/^model name[^:]*: //p' /proc/cpuinfo | head -1)
commit=$(git -C "$root" rev-parse --short HEAD 2>/dev/null || echo unknown)
compiler=$($cc --version | head -1)
printf 'date      %s\nos        %s\ncpu       %s\ncores     %s\ncompiler  %s\ncommit    %s\nreps      %s\n' \
    "$(date '+%F %R')" "$(uname -sr)" "$cpu" "$(nproc)" "$compiler" "$commit" "$reps"
echo "suite,test,c_ms,oms_ms,ratio,c_mb,oms_mb,ok,cpu,compiler,commit,reps" > results.csv
failed=0; ran=0

# once EXE ARGS... -> sets ms, mb, code, last
once() {
    local start end
    start=$(date +%s%N)
    if [ -x /usr/bin/time ]; then /usr/bin/time -o mem.txt -f %M "$@" > last_output.txt && code=0 || code=$?
    else "$@" > last_output.txt && code=0 || code=$?; fi
    end=$(date +%s%N)
    ms=$(( (end - start) / 1000000 ))
    mb=-; [ -x /usr/bin/time ] && mb=$(tail -1 mem.txt | awk '{printf "%.1f", $1/1024}')
    last=$(tail -n 1 last_output.txt)
}

suite() {   # name title language tests...
    local name=$1 title=$2 lang=$3; shift 3
    local tests=() t
    for t in "$@"; do
        [ -z "$only" ] || [[ $only == *",$t,"* ]] || [[ $only == *",${t%% *},"* ]] || continue
        tests+=("$t")
    done
    [ ${#tests[@]} -gt 0 ] || return 0
    rm -f "${name}_c" "${name}_oms"
    if [ "$lang" = cpp ]; then "$cxx" -std=c++17 -O3 -march=native "../$name.cpp" -o "${name}_c" -pthread
    else "$cc" -O3 -march=native "../$name.c" -o "${name}_c" -lm; fi
    "$oms" --make -O 3 -o "${name}_oms" "../$name.oms" > build.log 2>&1 && [ -x "${name}_oms" ] || { cat build.log; echo "OmogiScript could not build $name"; exit 1; }
    printf '\n%s\n%-11s %9s %9s %6s %8s %8s\n' "$title" name "$cc ms" "Omogi ms" ratio "$cc MB" "Omogi MB"
    local sum=0 n=0
    for t in "${tests[@]}"; do
        local bc=999999999 bo=999999999 i c_code c_last c_mb ok ratio note
        for ((i = 0; i < reps; i++)); do      # alternate, so a slow spell hits both
            once ./"${name}_c" $t; [ $ms -lt $bc ] && bc=$ms; c_code=$code; c_last=$last; c_mb=$mb
            once ./"${name}_oms" $t; [ $ms -lt $bo ] && bo=$ms
        done
        ok=true
        [ "$c_code" = 0 ] && [ "$code" = 0 ] || ok=false
        if [ "$name" = bench ]; then grep -q '^PASS' last_output.txt || ok=false      # it checks its own answer
        else [ "$c_last" = "$last" ] || ok=false; fi
        ratio=$(awk -v o="$bo" -v c="$bc" 'BEGIN{printf "%.3f", (o<1?1:o)/(c<1?1:c)}')
        note=""; [ $ok = true ] || { note="WRONG  $cc[$c_code]: $c_last  oms[$code]: $last"; failed=$((failed+1)); }
        printf '%-11s %9s %9s %6.2f %8s %8s %s\n' "$t" "$bc" "$bo" "$ratio" "$c_mb" "$mb" "$note"
        echo "$name,$t,$bc,$bo,$ratio,$c_mb,$mb,$ok,\"$cpu\",\"$compiler\",$commit,$reps" >> results.csv
        ran=1
        if [ $ok = true ]; then sum=$(awk -v s="$sum" -v r="$ratio" 'BEGIN{print s+log(r)}'); n=$((n+1)); fi
    done
    [ $n -lt 2 ] || awk -v s="$sum" -v n="$n" 'BEGIN{printf "%-11s %26.2f\n", "geomean", exp(s/n)}'
}

suite bench "Core (vs C)" c fib sieve nbody spectral fannkuch trees mandelbrot matmul collatz sort hash queens editdist crc32
suite bench_more "Library and language features (vs C++)" cpp strbuild strsearch list map virtual dtor fnptr closure trynothrow throw print fileio
suite bench_threads "Threads (vs C++)" cpp spawn mutex tnew
suite bench_extra "Scaling and allocation (vs C++)" cpp "par 1" "par 2" "par 4" "par 8" alloc

[ $ran = 1 ] || { echo "Nothing matched --only."; exit 1; }
printf '\nratio = OmogiScript time / %s time (below 1 means OmogiScript was faster). Saved to %s/results.csv\n' "$cc" "$out"
[ $failed = 0 ] || { echo "$failed test(s) gave a wrong result."; exit 1; }
