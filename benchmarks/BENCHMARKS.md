# Benchmarks

Fourteen benchmarks, one OmogiScript program, one C reference, and the same algorithm in each other language. Anyone can rerun them and compare.

## Run them

One command builds and runs every OmogiScript benchmark against C/C++, checks the results and saves `benchmarks/out/results.csv` with the CPU, compiler and commit.

```
benchmarks\bench.cmd   (Windows)
./benchmarks/bench.sh       (Linux)
```

It needs `oms` and clang (or gcc, with `-Cc gcc` / `--cc gcc`). Every test runs in C, C++, Rust, Go and Zig (0.17.0). The 14 core tests also run in the other of gcc/clang, Java, .NET and Node, whichever are installed; skip them with `-NoLanguages` / `--no-languages`. For every language it reports run time, peak memory and build time (Node has no build step). Other options: `-Quick` / `--quick`, `-Reps 5` / `--reps 5`, `-Only fib,map` / `--only fib,map`. Peak memory on Linux needs GNU time. For `throw` and `trynothrow`, C uses setjmp/longjmp, Rust returns `Result`, and Go and Zig return errors, so those rows compare error-handling styles. Go threads are goroutines.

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
- **Same algorithm, same sizes, same checks** in every language (`bench.c`, `bench.cpp`, `bench.rs`, `bench.go`, `bench.zig`, `bench.cs`, `Bench.java`, `bench.js`).
- **C is the baseline**, built with `gcc` or `clang -O3 -march=native`.
- **Whole-process wall time, best of N**, except the JIT. Startup of the JVM, .NET and Node is included. The `jit` time is the engine's own run time without compiling; `jit_total_ms` in the CSV is the whole process.
- **Other languages must match C.** The runner compares each language's output with the C output and marks a difference `WRONG`.
- **Weak spots are reported.** In the run below, `mandelbrot` (1.31x clang) is the slowest AOT case. `fib` on the JIT is 2.8x.
- **Wins are not all clean.** gcc (2.8x clang) and Rust (3.4x) are unusually slow on `editdist`, so OmogiScript's lead over them there says as much about them as about OmogiScript. In the other direction, gcc runs `fib` much faster than clang or OmogiScript (0.55x clang).
- **Some rows swing.** On one day, the gcc build of `trees` took 7.9 s in one run and 30 s in the suite. Confirm a surprising gap by running the two programs alternately.

## Results

| Setup | |
|---|---|
| Machine / CPU | 0M0G1, 11th Gen Intel Core i7-1165G7 @ 2.80GHz, 8 threads |
| OS | Windows NT 10.0.26300.0 |
| OmogiScript commit | `40bf99353` |
| Date | 28 December 2026 |
| Baseline compiler | clang 23.1.5 (MSYS2), `-O3 -march=native` |
| gcc, Rust, Go, Zig versions | not recorded |
| Repetitions (best of) | 5 |

Java, .NET, Node and Python were not part of this run. All timed rows passed their checks.

### Core benchmarks, milliseconds

| Benchmark | C (clang) | OmogiScript AOT | OmogiScript JIT (run) | JIT (whole process) | AOT / clang |
|---|---|---|---|---|---|
| fib | 347 | 334 | 959 | 1037 | 0.96 |
| sieve | 1113 | 1085 | 1019 | 1108 | 0.97 |
| nbody | 2587 | 3080 | 2957 | 3027 | 1.19 |
| spectral | 1516 | 1724 | 1679 | 1765 | 1.14 |
| fannkuch | 1532 | 1505 | 1487 | 1551 | 0.98 |
| trees | 9555 | 10059 | 10214 | 10305 | 1.05 |
| mandelbrot | 792 | 1037 | 1142 | 1223 | 1.31 |
| matmul | 270 | 266 | 228 | 343 | 0.98 |
| collatz | 469 | 489 | 527 | 628 | 1.04 |
| sort | 1094 | 1180 | 1141 | 1234 | 1.08 |
| hash | 140 | 122 | 115 | 203 | 0.87 |
| queens | 253 | 264 | 242 | 319 | 1.04 |
| editdist | 332 | 392 | 400 | 459 | 1.18 |
| crc32 | 186 | 184 | 183 | 244 | 0.98 |
| **geomean vs clang** | 1.00x | **1.05x** | 1.11x | 1.31x | |

### Every language, time relative to clang C (lower is faster)

| Test | OS AOT | OS JIT | gcc C | C++ | Zig | Rust | Go |
|---|---|---|---|---|---|---|---|
| fib | 0.96 | 2.77 | 0.55 | 1.03 | 0.95 | 1.00 | 2.07 |
| sieve | 0.97 | 0.92 | 0.97 | 0.94 | 0.97 | 0.97 | 1.04 |
| nbody | 1.19 | 1.14 | 1.00 | 1.02 | 0.57 | 1.29 | 1.30 |
| spectral | 1.14 | 1.11 | 1.04 | 1.04 | 1.04 | 0.96 | 1.60 |
| fannkuch | 0.98 | 0.97 | 1.10 | 1.09 | 1.37 | 0.88 | 1.14 |
| trees | 1.05 | 1.07 | 1.00 | 1.06 | 0.93 | 1.11 | 0.53 |
| mandelbrot | 1.31 | 1.44 | 1.22 | 1.02 | 1.29 | 1.28 | 1.49 |
| matmul | 0.98 | 0.84 | 1.03 | 0.89 | 2.41 | 0.85 | 3.87 |
| collatz | 1.04 | 1.12 | 0.97 | 1.05 | 1.04 | 1.02 | 2.00 |
| sort | 1.08 | 1.04 | 1.35 | 1.01 | 0.95 | 1.00 | 1.26 |
| hash | 0.87 | 0.82 | 1.00 | 1.05 | 1.07 | 1.00 | 1.41 |
| queens | 1.04 | 0.96 | 0.84 | 0.97 | 1.06 | 1.07 | 1.25 |
| editdist | 1.18 | 1.21 | 2.82 | 1.03 | 0.95 | 3.36 | 2.24 |
| crc32 | 0.98 | 0.98 | 1.00 | 1.00 | 0.99 | 1.00 | 1.17 |
| **geomean** | **1.05x** | **1.11x** | **1.06x** | **1.01x** | **1.06x** | **1.12x** | **1.45x** |

Against gcc, OmogiScript AOT has a geomean of 0.99x, or 1.06x without `editdist`.

### Library, threads and allocation, time relative to C++ (lower is faster)

These compare each language's own library and runtime, so they differ more than the core tests. For `throw`, the languages handle errors in different ways, so do not read that row as a speed ranking. Go threads are goroutines.

| Test | OS AOT | OS JIT | C | Zig | Rust | Go |
|---|---|---|---|---|---|---|
| strbuild | 4.29 | 5.12 | 3.08 | 0.69 | 1.29 | 1.41 |
| strsearch | 1.07 | 1.08 | 1.87 | 26.03 | 9.76 | 0.89 |
| list | 1.11 | 1.03 | 0.97 | 1.33 | 1.14 | 1.23 |
| map | 1.88 | 1.89 | 0.88 | 1.35 | 1.55 | 3.19 |
| virtual | 0.93 | 0.93 | 0.86 | 0.92 | 0.97 | 1.15 |
| dtor | 1.02 | 0.93 | 0.98 | 0.97 | 1.01 | 0.30 |
| fnptr | 1.41 | 1.70 | 0.97 | 1.56 | 1.66 | 2.32 |
| closure | 0.95 | 0.99 | 1.00 | 1.00 | 0.98 | 1.09 |
| trynothrow | 0.99 | 0.95 | 1.17 | 0.97 | 0.97 | 1.17 |
| throw | 0.01 | 0.00 | 0.53 | 0.01 | 0.02 | 0.01 |
| print | 1.47 | 1.67 | 0.91 | 0.89 | 0.24 | 0.56 |
| fileio | 1.04 | 1.00 | 0.94 | 0.90 | 0.93 | 0.86 |
| spawn | 0.74 | 0.88 | 0.98 | 1.77 | 0.80 | 0.03 |
| mutex | 1.36 | 1.73 | 0.98 | 0.47 | 3.69 | 1.08 |
| tnew | 0.90 | 0.82 | 0.89 | 0.88 | 1.04 | 0.27 |
| par 1 | 0.94 | 0.86 | 0.94 | 1.57 | 1.50 | 2.97 |
| par 2 | 0.88 | 0.82 | 0.97 | 1.21 | 1.15 | 1.93 |
| par 4 | 0.78 | 0.81 | 0.91 | 1.49 | 1.45 | 1.87 |
| par 8 | 0.98 | 0.91 | 1.00 | 1.44 | 1.40 | 1.93 |
| alloc | 1.06 | 1.06 | 1.03 | 1.02 | 1.03 | 5.05 |

## Rules for publishing a number

1. Run on a quiet machine, power plugged in, no other heavy programs.
2. Use the standard sizes, release/`-O3` builds, and at least 5 repetitions.
3. Publish the machine, OS, compiler versions and OmogiScript commit with the number.
4. Do not publish a result for a benchmark that printed `FAIL` or `WRONG`.
5. Do not copy numbers from another machine into this table.