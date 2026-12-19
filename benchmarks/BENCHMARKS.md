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
- **Weak spots are reported.** In the December 2026 run below, `fib` (call-heavy recursion) is the slowest case for OmogiScript (3.3x C AOT, 4.7x JIT). `trees` (3.2x, allocator-bound) and `collatz` (2.2x) are also slow.
- **Wins are not all clean.** gcc is unusually slow on `editdist` (Go also beats it there), so the OmogiScript 0.45x on that benchmark says as much about the baseline as about OmogiScript. Check against clang before quoting it.

## Results

December 2026 run of `run_bench.ps1`. Raw output is in `bench_results_0M0G1.csv`, `bench_langs_0M0G1.csv` and `bench_build_0M0G1.csv`. All 14 benchmarks printed `PASS` for OmogiScript (JIT and AOT) and every other language's output matched C.

| Setup | |
|---|---|
| Machine / CPU | 0M0G1, 11th Gen Intel Core i7-1165G7 @ 2.80GHz |
| OS | Windows (version not recorded for this run; fill in) |
| OmogiScript commit | not recorded (fill in) |
| C compiler and version | gcc `-O3 -march=native` (exact version not recorded; fill in) |
| Rust / Go / Java / .NET / Node versions | rustc 1.93.0 / go 1.27.4 / javac 21.0.13.1 / .NET SDK 10.0.401 / Node v25.5.0 |
| Repetitions (best of) | 3 (rule 2 below asks for at least 5; rerun with `-Reps 5` before quoting) |

OmogiScript JIT time is the engine's own run time, without compile. Other columns are whole-process wall time.

| Benchmark | C (ms) | OmogiScript AOT (ms) | OmogiScript JIT (ms) | Rust (ms) | AOT / C | JIT / C |
|---|---|---|---|---|---|---|
| fib | 170 | 558 | 806 | 282 | 3.28 | 4.74 |
| sieve | 972 | 1760 | 1656 | 1803 | 1.81 | 1.70 |
| nbody | 2890 | 3062 | 3140 | 3436 | 1.06 | 1.09 |
| spectral | 1159 | 1305 | 1269 | 1200 | 1.13 | 1.09 |
| fannkuch | 1558 | 1505 | 1489 | 1474 | 0.97 | 0.96 |
| trees | 7643 | 24862 | 24493 | 25543 | 3.25 | 3.20 |
| mandelbrot | 2640 | 3232 | 3177 | 2982 | 1.22 | 1.20 |
| matmul | 707 | 636 | 643 | 697 | 0.90 | 0.91 |
| collatz | 1135 | 2473 | 2515 | 1258 | 2.18 | 2.22 |
| sort | 3075 | 2761 | 2508 | 2748 | 0.90 | 0.82 |
| hash | 245 | 277 | 226 | 324 | 1.13 | 0.92 |
| queens | 485 | 633 | 553 | 653 | 1.31 | 1.14 |
| editdist | 2963 | 1343 | 1338 | 3702 | 0.45 | 0.45 |
| crc32 | 625 | 635 | 609 | 679 | 1.02 | 0.97 |
| **geomean** | | | | | **1.28x** | **1.27x** |

Slowdown vs C for every language (1.00 = same speed as C, lower is better):

| Benchmark | OS AOT | OS JIT | Rust | Go | Java | .NET | Node |
|---|---|---|---|---|---|---|---|
| fib | 3.28 | 4.74 | 1.66 | 2.96 | 2.82 | 2.69 | 6.08 |
| sieve | 1.81 | 1.70 | 1.85 | 1.78 | 2.09 | 2.03 | 2.62 |
| nbody | 1.06 | 1.09 | 1.19 | 1.30 | 1.04 | 1.20 | 2.05 |
| spectral | 1.13 | 1.09 | 1.04 | 1.46 | 2.84 | 1.50 | 2.39 |
| fannkuch | 0.97 | 0.96 | 0.95 | 1.00 | 1.12 | 1.15 | 1.58 |
| trees | 3.25 | 3.20 | 3.34 | 1.12 | 0.36 | 0.78 | 1.13 |
| mandelbrot | 1.22 | 1.20 | 1.13 | 1.29 | 1.53 | 1.26 | 1.38 |
| matmul | 0.90 | 0.91 | 0.99 | 3.10 | 2.84 | 4.12 | 7.01 |
| collatz | 2.18 | 2.22 | 1.11 | 1.87 | 2.24 | 2.08 | 11.66 |
| sort | 0.90 | 0.82 | 0.89 | 0.90 | 1.09 | 1.01 | 1.56 |
| hash | 1.13 | 0.92 | 1.32 | 1.33 | 2.38 | 1.98 | 3.56 |
| queens | 1.31 | 1.14 | 1.35 | 1.44 | 1.65 | 1.76 | 2.21 |
| editdist | 0.45 | 0.45 | 1.25 | 0.88 | 1.96 | 1.80 | 2.45 |
| crc32 | 1.02 | 0.97 | 1.09 | 1.26 | 1.35 | 1.30 | 1.30 |
| **geomean** | **1.28x** | **1.27x** | **1.28x** | **1.44x** | **1.61x** | **1.61x** | **2.59x** |

Reading it: OmogiScript is level with Rust on the geometric mean, ahead of Go, Java, .NET and Node, and not faster than C overall. It is slower than C on `fib`, `trees`, `collatz` and `sieve`, and faster than C on `fannkuch`, `matmul`, `sort` and `editdist`. Build times (one build of all benchmarks per tool) are in `bench_build_0M0G1.csv`; they are not like-for-like, and the 28 ms OmogiScript AOT figure there is surprisingly low and is not quoted here until it is explained (a cached build is likely).

Raw numbers are committed as `bench_results_<machine>.csv`, `bench_langs_<machine>.csv` and `bench_build_<machine>.csv`, so several machines can be compared.

## Rules for publishing a number

1. Run on a quiet machine, power plugged in, no other heavy programs.
2. Use the standard sizes, release/`-O3` builds, and at least 5 repetitions.
3. Publish the machine, OS, compiler versions and OmogiScript commit with the number.
4. Do not publish a result for a benchmark that printed `FAIL` or `WRONG`.
5. Do not copy numbers from another machine into this table.