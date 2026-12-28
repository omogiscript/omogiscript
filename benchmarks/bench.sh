#!/usr/bin/env bash
# All OmogiScript benchmarks against C/C++ in one run (Linux). Usage: ./benchmarks/bench.sh [options]
#   --quick          1 repetition instead of 3
#   --reps N         best of N
#   --only fib,map   just these
#   --cc gcc         compare with gcc/g++ instead of clang/clang++
#   --oms PATH       the engine to test
#   --no-languages   skip the other languages (also --skip-langs)
#   --langs go,rust  which of rust,go,zig,java,dotnet,node to run
#   --skip-aot --skip-c --skip-os   skip OmogiScript AOT, the C/C++ reference, or all of OmogiScript
#   --timeout N      limit in seconds for each run (default 300)
# Every test runs in C, C++, Rust, Go and Zig. The 14 core tests also run in the other C compiler, Java, .NET and Node, whichever are installed.
# Reports run time, peak memory and build time. Peak memory needs GNU time (/usr/bin/time).
set -euo pipefail
export LC_ALL=C
here=$(cd "$(dirname "$0")" && pwd); root=$(dirname "$here"); out=$here/out
reps=3; only=""; cc=""; oms=""; langs_on=1
pick=",rust,go,zig,java,dotnet,node,"; skip_aot=0; skip_c=0; skip_os=0; limit=300
while [ $# -gt 0 ]; do
    case $1 in
        --quick) reps=1 ;;
        --reps) reps=$2; shift ;;
        --only) only=",$2,"; shift ;;
        --cc) cc=$2; shift ;;
        --oms) oms=$(realpath "$2"); shift ;;
        --no-languages|--skip-langs) langs_on=0 ;;
        --langs) pick=",$2,"; shift ;;
        --skip-aot) skip_aot=1 ;;
        --skip-c) skip_c=1 ;;
        --skip-os) skip_os=1 ;;
        --timeout) limit=$2; shift ;;
        *) sed -n '2,16p' "$0"; exit 1 ;;
    esac
    shift
done
[ -n "$oms" ] || { [ -x "$root/bin/linux/oms" ] && oms=$root/bin/linux/oms; } || oms=$(command -v oms || true)
[ $skip_os = 1 ] || [ -x "$oms" ] || { echo "oms not found. Build it, or pass --oms PATH."; exit 1; }
[ -n "$cc" ] || { command -v clang >/dev/null && cc=clang || cc=gcc; }
case $cc in clang*) cxx=${cc/clang/clang++} ;; gcc*) cxx=${cc/gcc/g++} ;; *) echo "--cc must be clang or gcc"; exit 1 ;; esac
command -v "$cc" >/dev/null && command -v "$cxx" >/dev/null || { echo "need $cc and $cxx on PATH"; exit 1; }
mkdir -p "$out"; cd "$out"

cpu=$(sed -n 's/^model name[^:]*: //p' /proc/cpuinfo | head -1)
commit=$(git -C "$root" rev-parse --short HEAD 2>/dev/null || echo unknown)
compiler=$($cc --version | head -1)
printf 'date      %s\nos        %s\ncpu       %s\ncores     %s\ncompiler  %s\ncommit    %s\nreps      %s\n' \
    "$(date '+%F %R')" "$(uname -sr)" "$cpu" "$(nproc)" "$compiler" "$commit" "$reps"
echo "suite,test,lang,ms,vs_c,mb,ok,cpu,compiler,commit,reps,jit_total_ms,jit_compile_ms,jit_codegen_ms" > results.csv
machine=$(uname -n)
failed=0; ran=0

row() { echo "$1,$2,$3,$4,$5,$6,$7,\"$cpu\",\"$compiler\",$commit,$reps,${8:-},${9:-},${10:-}" >> results.csv; }
has() { command -v "$1" >/dev/null 2>&1; }

# build LANG SUITE -> builds one program; returns non-zero on failure
build() {
    local lang=$1 name=$2 flags="-O3 -march=native"
    case $lang in
        "$cc")  "$cc" $flags ../bench.c -o "${name}_c" -lm -pthread ;;
        cpp)    "$cxx" -std=c++17 $flags ../bench.cpp -o "${name}_cpp" -pthread ;;
        oms)    "$oms" --make -O 3 -o "${name}_oms" ../bench.oms && [ -x "${name}_oms" ] ;;
        gcc|clang) "$lang" $flags ../bench.c -o "bench_$lang" -lm -pthread ;;
        rust)   rustc -C opt-level=3 -C target-cpu=native -C codegen-units=1 -o bench_rust ../bench.rs ;;
        go)     # Go caches builds, so each repetition compiles a copy that differs by a comment.
                { cat ../bench.go; echo "// $(date +%s%N)"; } > bench_go_src.go && go build -o bench_go bench_go_src.go ;;
        java)   javac -d java_out ../Bench.java ;;
        dotnet) rm -rf ../dotnet/obj ../dotnet/bin
                dotnet restore ../dotnet/bench.csproj -p:TargetFramework="net$(dotnet --version | cut -d. -f1).0" --nologo &&
                dotnet build ../dotnet/bench.csproj --no-restore -c Release -o dotnet_out -p:TargetFramework="net$(dotnet --version | cut -d. -f1).0" --nologo ;;
        zig)    zig build-exe -O ReleaseFast -mcpu=native -lc -femit-bin=bench_zig ../bench.zig ;;
        node|jit) true ;;
    esac
}

# command for LANG SUITE, into the array cmd
command_for() {
    case $1 in
        "$cc")  cmd=("./$2_c") ;;
        oms)    cmd=("./$2_oms") ;;
        cpp)    cmd=("./$2_cpp") ;;
        jit)    cmd=(env OMOGISCRIPT_TIMINGS=1 "$oms" ../bench.oms) ;;
        gcc|clang|rust|go|zig) cmd=("./bench_$1") ;;
        java)   cmd=(java -cp java_out Bench) ;;
        dotnet) cmd=(dotnet dotnet_out/bench_dotnet.dll) ;;
        node)   cmd=(node ../bench.js) ;;
    esac
}

# once OUTFILE COMMAND... -> sets ms, mb, code
once() {
    local file=$1 start end; shift
    start=$(date +%s%N)
    if [ -x /usr/bin/time ]; then /usr/bin/time -o mem.txt -f %M timeout "$limit" "$@" > "$file" 2> err.txt && code=0 || code=$?
    else timeout "$limit" "$@" > "$file" 2> err.txt && code=0 || code=$?; fi
    end=$(date +%s%N)
    ms=$(( (end - start) / 1000000 )); [ $ms -gt 0 ] || ms=1
    mb=-; [ ! -x /usr/bin/time ] || mb=$(tail -1 mem.txt | awk '{printf "%.1f", $1/1024}')
}

# last "<key> ... <number>" in the engine's OMOGISCRIPT_TIMINGS output, or nothing
timing() { cat err.txt out_jit.txt | grep -oE "$1[^0-9]{0,5}[0-9]+(\.[0-9]+)?" | tail -1 | grep -oE '[0-9]+(\.[0-9]+)?$' || true; }
less() { [ -z "$2" ] || awk -v a="$1" -v b="$2" 'BEGIN{exit !(a<b)}'; }

# Same answer as the C program? Numbers may differ in the last printed digit.
same() {
    [ "$(wc -l < "$1")" = "$(wc -l < "$2")" ] && awk '
        NR == FNR { want[FNR] = $0; next }
        $0 != want[FNR] { d = $0 - want[FNR]; if ($0 !~ /^-?[0-9.]+$/ || d > 5e-9 || d < -5e-9) exit 1 }' "$2" "$1"
}

table() {   # title, array of values keyed "test|lang"
    local title=$1 l t; local -n values=$2
    printf '\n%s\n%-11s' "$title" name; for l in "${langs[@]}"; do printf '%9s' "$l"; done; echo
    for t in "${tests[@]}"; do printf '%-11s' "$t"; for l in "${langs[@]}"; do printf '%9s' "${values[$t|$l]:--}"; done; echo; done
}

suite() {   # name title tests...
    local name=$1 title=$2; shift 2
    local t l r
    tests=()
    for t in "$@"; do
        [ -z "$only" ] || [[ $only == *",$t,"* ]] || [[ $only == *",${t%% *},"* ]] || continue
        tests+=("$t")
    done
    [ ${#tests[@]} -gt 0 ] || return 0
    printf '\n=== %s ===\n' "$title"

    local want=()
    [ $skip_c = 1 ] || want+=("$cc" cpp)
    if [ $skip_os = 0 ]; then [ $skip_aot = 1 ] || want+=(oms); want+=(jit); fi
    if [ $langs_on = 1 ] && [[ $pick == *",rust,"* ]] && has rustc; then want+=(rust); fi
    if [ $langs_on = 1 ] && [[ $pick == *",go,"* ]] && has go; then want+=(go); fi
    if [ $langs_on = 1 ] && [[ $pick == *",zig,"* ]] && has zig; then want+=(zig); fi
    if [ "$name" = bench ] && [ $langs_on = 1 ]; then
        [ "$cc" = clang ] && ! has gcc || [ "$cc" = gcc ] && ! has clang || want+=("$([ "$cc" = clang ] && echo gcc || echo clang)")
        local o
        for o in java dotnet node; do
            [[ $pick == *",$o,"* ]] || continue
            case $o in java) has javac && has java ;; *) has $o ;; esac && want+=("$o") || true
        done
    fi

    langs=(); local -A built=()
    for l in "${want[@]}"; do
        local best=999999999 ok=1 start
        for ((r = 0; r < reps; r++)); do
            # remove the last result, or a compiler may report it "up to date" and do nothing
            case $l in "$cc") rm -f "${name}_c" ;; oms) rm -f "${name}_oms" ;; cpp) rm -f "${name}_cpp" ;; gcc|clang|rust|go|zig) rm -f "bench_$l" ;; esac
            start=$(date +%s%N)
            build "$l" "$name" > build.log 2>&1 || { ok=0; break; }
            ms=$(( ($(date +%s%N) - start) / 1000000 )); [ $ms -ge $best ] || best=$ms
        done
        if [ $ok = 0 ]; then
            cat build.log
            case $l in "$cc"|oms) echo "$l could not build $name"; exit 1 ;; esac
            echo "$l: build failed, skipped"; failed=$((failed+1)); continue
        fi
        langs+=("$l")
        [ "$l" = node ] || [ "$l" = jit ] || { built[$l]=$best; row "$name" "(build)" "$l" "$best" "" "" true; }
    done

    local -A time_ms=() mem=() logsum=() count=()
    local jit_lines=()
    if [ $skip_os = 0 ]; then   # compile only
        local s0=$(date +%s%N)
        if "$oms" --dry ../bench.oms > dry.log 2>&1; then
            local dry=$(( ($(date +%s%N) - s0) / 1000000 ))
            echo "oms --dry (compile only): $dry ms"; row "$name" "(dry)" oms "$dry" "" "" true
        fi
    fi
    local wrong=()
    for t in "${tests[@]}"; do
        local -A best_ms=() last_mb=() last_code=()
        local total="" comp="" gen="" v
        for ((r = 0; r < reps; r++)); do      # one language after another, then again, so a slow spell hits all
            for l in "${langs[@]}"; do
                [ "${last_code[$l]:-}" != 124 ] || continue    # timed out already
                command_for "$l" "$name"
                once "out_$l.txt" "${cmd[@]}" $t
                if [ $l = jit ]; then   # time = the engine's own run_ms; total = whole process
                    ! less "$ms" "$total" || total=$ms
                    v=$(timing compile_total_ms); [ -z "$v" ] || ! less "$v" "$comp" || comp=$v
                    v=$(timing codegen_ms); [ -z "$v" ] || ! less "$v" "$gen" || gen=$v
                    v=$(timing run_ms); [ -z "$v" ] || ms=$v
                fi
                ! less "$ms" "${best_ms[$l]:-}" || best_ms[$l]=$ms
                last_mb[$l]=$mb; last_code[$l]=$code
            done
        done
        for l in "${langs[@]}"; do
            local ok=true ratio ref=$cc
            [ -n "${best_ms[$l]:-}" ] || continue
            [ -n "${best_ms[$cc]:-}" ] || ref=cpp
            [ ${last_code[$l]} = 0 ] || ok=false
            if [ "$name" != bench ]; then [ $skip_c = 1 ] || [ "$(tail -n 1 "out_$l.txt")" = "$(tail -n 1 "out_$ref.txt")" ] || ok=false
            elif [ $l = oms ] || [ $l = jit ]; then grep -q '^PASS' "out_$l.txt" || ok=false      # it checks its own answer
            elif [ $l != "$cc" ] && [ $skip_c = 0 ]; then same "out_$l.txt" "out_$cc.txt" || ok=false; fi
            ratio=""
            if [ $skip_c = 0 ] && [ "${last_code[$cc]:-}" = 0 ]; then ratio=$(awk -v o="${best_ms[$l]}" -v c="${best_ms[$cc]}" 'BEGIN{printf "%.3f", o/c}'); fi
            if [ $ok = true ]; then
                [ -z "$ratio" ] || { logsum[$l]=$(awk -v s="${logsum[$l]:-0}" -v r="$ratio" 'BEGIN{print s+log(r)}'); count[$l]=$(( ${count[$l]:-0} + 1 )); }
            else failed=$((failed+1)); wrong+=("WRONG  $t in $l [exit ${last_code[$l]}]: $(tail -n 1 "out_$l.txt")"); fi
            time_ms["$t|$l"]=${best_ms[$l]}; mem["$t|$l"]=${last_mb[$l]}
            if [ $l = jit ]; then
                row "$name" "$t" "$l" "${best_ms[$l]}" "$ratio" "${last_mb[$l]}" $ok "$total" "$comp" "$gen"
                jit_lines+=("$(printf '%-11s%9s%9s%9s' "$t" "${total:--}" "${comp:--}" "${gen:--}")")
            else row "$name" "$t" "$l" "${best_ms[$l]}" "$ratio" "${last_mb[$l]}" $ok; fi
            ran=1
        done
        echo "  $t done"
    done

    table "Run time (ms)" time_ms
    printf '%-11s' "vs $cc"
    for l in "${langs[@]}"; do
        if [ -n "${count[$l]:-}" ]; then awk -v s="${logsum[$l]}" -v n="${count[$l]}" 'BEGIN{printf "%9.2f", exp(s/n)}'; else printf '%9s' -; fi
    done
    echo "   (geomean, lower is faster)"
    if [ ${#jit_lines[@]} -gt 0 ]; then
        printf '\nJIT detail (ms)\n%-11s%9s%9s%9s\n' name total compile codegen; printf '%s\n' "${jit_lines[@]}"
    fi
    table "Peak memory (MB)" mem
    printf '\nBuild time (ms)\n%-11s' name; for l in "${langs[@]}"; do printf '%9s' "$l"; done
    printf '\n%-11s' "$name"; for l in "${langs[@]}"; do printf '%9s' "${built[$l]:--}"; done; echo
    [ ${#wrong[@]} = 0 ] || printf '%s\n' "${wrong[@]}"
}

suite bench "Core (vs C)" fib sieve nbody spectral fannkuch trees mandelbrot matmul collatz sort hash queens editdist crc32
suite bench_more "Library and language features (vs C++)" strbuild strsearch list map virtual dtor fnptr closure trynothrow throw print fileio
suite bench_threads "Threads (vs C++)" spawn mutex tnew
suite bench_extra "Scaling and allocation (vs C++)" "par 1" "par 2" "par 4" "par 8" alloc

[ $ran = 1 ] || { echo "Nothing matched --only."; exit 1; }
# per-machine copies, so several devices can be compared
split() { awk -F, "NR==1 || ($2)" results.csv > "bench_$1_$machine.csv"; }
split results '$2!="(build)" && ($3=="oms" || $3=="jit")'
split langs '$2!="(build)" && $3!="oms" && $3!="jit"'
split build '$2=="(build)" || $2=="(dry)"'
printf '\nSaved to %s/results.csv\n' "$out"
[ $failed = 0 ] || { echo "$failed result(s) were wrong or failed to build."; exit 1; }
