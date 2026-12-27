# Benchmarks

Fourteen benchmarks, one OmogiScript program, one C reference, and the same algorithm in each other language. Anyone can rerun them and compare.

## Run one benchmark

The benchmark and its size are command-line arguments, the same as in `bench.c`:

```
oms benchmarks/bench.oms fib 40                     # JIT
oms benchmarks/bench.oms nbody 50000000

oms benchmarks/bench.oms --make -O 3 -o bench_oms.exe   # one native executable
bench_oms.exe sieve 100000000
bench_oms.exe trees                                  # no size = standard size
```

| Benchmark | Standard size | What it stresses |
|---|---|---|
| `fib` | 40 | call-heavy recursion |
| `sieve` | 100000000 | memory and tight loops |
| `nbody` | 50000000 | floating point, `sqrt` |
| `spectral` | 5500 | floating-point division in nested loops |
| `fannkuch` | 11 | integer array shuffling |
| `trees` | 20 | `new` / `delete`, struct pointers, recursion |
| `mandelbrot` | 4000 | floating-point loop with branching |
| `matmul` | 1000 | cache and memory access, flops |
| `collatz` | 3000000 | integer division and branching |
| `sort` | 10000000 | recursive quicksort, random memory access |
| `hash` | 4000000 | open-addressing hash table, cache misses |
| `queens` | 14 | bitmask recursion |
| `editdist` | 20000 | 2D dynamic programming |
| `crc32` | 100000000 | table lookups and bit operations |

Options go before the file; everything after it is passed to the program (syntax guide §2).

## Why these results can be trusted

- **Sizes come from `argv`.** The compiler cannot fold the work away at compile time, in AOT or in the JIT.
- **Every run checks its own answer** and prints `PASS`, `FAIL` or `N/A`. A `FAIL` exits with code 2. Timings of a wrong result are discarded.
  - `fib` is checked against an iterative computation for any size.
  - `sieve`, `nbody`, `spectral` and `fannkuch` are checked against Computer Language Benchmarks Game values.
  - `trees` is checked against a closed form, and `queens` against the known solution counts.
  - `mandelbrot`, `matmul`, `collatz`, `sort`, `hash`, `editdist` and `crc32` are checked against values produced by `bench.c` (standard size plus one small size each). `sort` also checks that its output is sorted.
  - Sizes with no known value print `N/A`; compare the output with `bench_c` instead.
- **Same algorithm, same sizes, same checks** in every language (`bench.c`, `bench.rs`, `bench.go`, `bench.cs`, `Bench.java`, `bench.js`, `bench.py`).
- **C is the baseline**, built with `gcc` or `clang -O3 -march=native`.
- **Whole-process wall time, best of N.** Startup of the JVM, .NET and Node is included, as is the OmogiScript JIT compile.
- **Other languages must match C.** `run_bench.ps1` compares each language's output with the C output and marks a difference `WRONG`.
- **Weak spots are reported.** In the run below, `collatz` (4.6x C AOT), `hash` (1.8x) and `sieve` (1.6x) are the slowest AOT cases. `fib` is 1.4x AOT but 4.8x JIT.
- **Wins are not all clean.** gcc is unusually slow on `editdist` (Go also beats it there), so the OmogiScript 0.43x says as much about the baseline as about OmogiScript. Check against clang before quoting it.
- **Some rows swing.** On the same day, the gcc build of `trees` took 7.9 s in one run and 31.8 s in the suite. Confirm a surprising gap by running the two programs alternately.

## Results

Run of `run_bench.ps1` on 27 December 2026.

| Setup | |
|---|---|
| Machine / CPU | 0M0G1, 11th Gen Intel Core i7-1165G7 @ 2.80GHz |
| OS | Windows (version not recorded) |
| OmogiScript commit | not recorded |
| C compiler | gcc `-O3 -march=native` (version not recorded) |
| Repetitions | not recorded (rule 2 below asks for at least 5) |

OmogiScript JIT time is the engine's own run time, without compile. Other columns are whole-process wall time. `collatz` was measured before `bench.oms` was changed to use the same odd test as `bench.c`.

| Benchmark | C (ms) | OmogiScript AOT (ms) | OmogiScript JIT (ms) | Rust (ms) | AOT / C | JIT / C |
|---|---|---|---|---|---|---|
| fib | 187 | 270 | 891 | 283 | 1.44 | 4.76 |
| sieve | 997 | 1591 | 1750 | 1884 | 1.60 | 1.76 |
| nbody | 7298 | 9602 | 9535 | 11094 | 1.32 | 1.31 |
| spectral | 3674 | 4162 | 4339 | 3844 | 1.13 | 1.18 |
| fannkuch | 2315 | 2318 | 2303 | 6095 | 1.00 | 0.99 |
| trees | 31775 | 34247 | 33726 | 35744 | 1.08 | 1.06 |
| mandelbrot | 4248 | 4528 | 4537 | 4572 | 1.07 | 1.07 |
| matmul | 868 | 779 | 818 | 983 | 0.90 | 0.94 |
| collatz | 694 | 3222 | 3321 | 1742 | 4.64 | 4.79 |
| sort | 2361 | 1410 | 1240 | 1768 | 0.60 | 0.53 |
| hash | 147 | 259 | 174 | 377 | 1.76 | 1.18 |
| queens | 684 | 830 | 715 | 847 | 1.21 | 1.05 |
| editdist | 4079 | 1758 | 1760 | 4946 | 0.43 | 0.43 |
| crc32 | 825 | 772 | 794 | 882 | 0.94 | 0.96 |
| **geomean** | | | | | **1.16x** | **1.23x** |

Slowdown vs C for every language (1.00 = same speed as C, lower is better):

| Benchmark | OS AOT | OS JIT | Rust | Go | Java | .NET | Node |
|---|---|---|---|---|---|---|---|
| fib | 1.44 | 4.76 | 1.51 | 2.57 | 2.52 | 2.57 | 5.80 |
| sieve | 1.60 | 1.76 | 1.89 | 1.81 | 2.07 | 2.05 | 2.49 |
| nbody | 1.32 | 1.31 | 1.52 | 1.56 | 1.38 | 1.62 | 2.43 |
| spectral | 1.13 | 1.18 | 1.05 | 1.44 | 2.85 | 1.97 | 2.37 |
| fannkuch | 1.00 | 0.99 | 2.63 | 2.90 | 1.76 | 1.43 | 1.60 |
| trees | 1.08 | 1.06 | 1.12 | 0.26 | 0.13 | 0.23 | 0.37 |
| mandelbrot | 1.07 | 1.07 | 1.08 | 1.11 | 1.39 | 1.14 | 1.18 |
| matmul | 0.90 | 0.94 | 1.13 | 3.52 | 1.61 | 1.61 | 7.93 |
| collatz | 4.64 | 4.79 | 2.51 | 4.43 | 4.37 | 2.28 | 25.76 |
| sort | 0.60 | 0.53 | 0.75 | 0.62 | 0.71 | 0.57 | 1.07 |
| hash | 1.76 | 1.18 | 2.56 | 3.31 | 4.93 | 4.14 | 4.27 |
| queens | 1.21 | 1.05 | 1.24 | 1.35 | 1.53 | 1.61 | 2.11 |
| editdist | 0.43 | 0.43 | 1.21 | 0.84 | 1.86 | 1.73 | 2.52 |
| crc32 | 0.94 | 0.96 | 1.07 | 1.25 | 1.37 | 0.96 | 1.33 |
| **geomean** | **1.16x** | **1.23x** | **1.41x** | **1.53x** | **1.58x** | **1.43x** | **2.50x** |

Python was not part of this run.

Raw numbers are committed as `bench_results_<machine>.csv`, `bench_langs_<machine>.csv` and `bench_build_<machine>.csv`, so several machines can be compared.

## Rules for publishing a number

1. Run on a quiet machine, power plugged in, no other heavy programs.
2. Use the standard sizes, release/`-O3` builds, and at least 5 repetitions.
3. Publish the machine, OS, compiler versions and OmogiScript commit with the number.
4. Do not publish a result for a benchmark that printed `FAIL` or `WRONG`.
5. Do not copy numbers from another machine into this table.