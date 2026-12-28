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

The benchmark and its size are command-line arguments, the same as in `bench.cpp`:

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
  - `mandelbrot`, `matmul`, `collatz`, `sort`, `hash`, `editdist` and `crc32` are checked against values produced by `bench.cpp` (standard size plus one small size each). `sort` also checks that its output is sorted.
  - Sizes with no known value print `N/A`; compare the output with `bench_c` instead.
- **Same algorithm, same sizes, same checks** in every language (`bench.cpp`, `bench.rs`, `bench.go`, `bench.cs`, `Bench.java`, `bench.js`, `bench.py`).
- **C is the baseline**, built with `gcc` or `clang -O3 -march=native`.
- **Whole-process wall time, best of N.** Startup of the JVM, .NET and Node is included, as is the OmogiScript JIT compile.
- **Other languages must match C.** The runner compares each language's output with the C output and marks a difference `WRONG`.
- **Weak spots are reported.** In the run below, `fannkuch` (1.4x C AOT, but level on JIT) is the slowest AOT case. `fib` is 1.1x AOT but 3.1x JIT.
- **Wins are not all clean.** gcc is unusually slow on `editdist` (Go also beats it there), so the OmogiScript 0.49x says as much about the baseline as about OmogiScript. Check against clang before quoting it.
- **Some rows swing.** On one day, the gcc build of `trees` took 7.9 s in one run and 30 s in the suite. Confirm a surprising gap by running the two programs alternately.

## Results

Run of the old `run_bench.ps1 -Reps 5` script (since removed) in December 2026.

| Setup | |
|---|---|
| Machine / CPU | 0M0G1, 11th Gen Intel Core i7-1165G7 @ 2.80GHz |
| OS | Windows (version not recorded) |
| OmogiScript commit | not recorded |
| C compiler | gcc `-O3 -march=native` (version not recorded) |
| Repetitions (best of) | 5 |

OmogiScript JIT time is the engine's own run time, without compile. Other columns are whole-process wall time.

| Benchmark | C (ms) | OmogiScript AOT (ms) | OmogiScript JIT (ms) | Rust (ms) | AOT / C | JIT / C |
|---|---|---|---|---|---|---|
| fib | 320 | 351 | 998 | 395 | 1.10 | 3.12 |
| sieve | 1119 | 1089 | 1092 | 1083 | 0.97 | 0.98 |
| nbody | 3732 | 3943 | 4159 | 5018 | 1.06 | 1.11 |
| spectral | 1615 | 1723 | 1668 | 1605 | 1.07 | 1.03 |
| fannkuch | 2025 | 2875 | 2087 | 6392 | 1.42 | 1.03 |
| trees | 30202 | 34849 | 32887 | 36296 | 1.15 | 1.09 |
| mandelbrot | 2857 | 1894 | 1953 | 4297 | 0.66 | 0.68 |
| matmul | 803 | 776 | 754 | 913 | 0.97 | 0.94 |
| collatz | 568 | 605 | 586 | 658 | 1.07 | 1.03 |
| sort | 1801 | 1597 | 1509 | 1382 | 0.89 | 0.84 |
| hash | 159 | 162 | 163 | 207 | 1.02 | 1.03 |
| queens | 257 | 313 | 304 | 329 | 1.22 | 1.18 |
| editdist | 1547 | 754 | 663 | 1885 | 0.49 | 0.43 |
| crc32 | 839 | 817 | 794 | 884 | 0.97 | 0.95 |
| **geomean** | | | | | **0.98x** | **1.01x** |

Slowdown vs C for every language (1.00 = same speed as C, lower is better):

| Benchmark | OS AOT | OS JIT | Rust | Go | Java | .NET | Node |
|---|---|---|---|---|---|---|---|
| fib | 1.10 | 3.12 | 1.23 | 2.13 | 2.05 | 1.90 | 4.14 |
| sieve | 0.97 | 0.98 | 0.97 | 1.01 | 1.09 | 1.05 | 1.26 |
| nbody | 1.06 | 1.11 | 1.34 | 1.28 | 1.05 | 1.20 | 1.90 |
| spectral | 1.07 | 1.03 | 0.99 | 1.41 | 2.71 | 1.38 | 2.20 |
| fannkuch | 1.42 | 1.03 | 3.16 | 3.29 | 3.91 | 3.78 | 4.78 |
| trees | 1.15 | 1.09 | 1.20 | 0.39 | 0.12 | 0.22 | 0.39 |
| mandelbrot | 0.66 | 0.68 | 1.50 | 1.54 | 1.93 | 1.63 | 1.65 |
| matmul | 0.97 | 0.94 | 1.14 | 3.54 | 1.81 | 1.84 | 8.04 |
| collatz | 1.07 | 1.03 | 1.16 | 1.98 | 2.32 | 2.30 | 12.30 |
| sort | 0.89 | 0.84 | 0.77 | 0.83 | 0.99 | 0.91 | 1.31 |
| hash | 1.02 | 1.03 | 1.30 | 1.41 | 2.30 | 1.90 | 3.56 |
| queens | 1.22 | 1.18 | 1.28 | 1.42 | 1.77 | 1.91 | 2.22 |
| editdist | 0.49 | 0.43 | 1.22 | 0.87 | 1.90 | 1.77 | 2.55 |
| crc32 | 0.97 | 0.95 | 1.05 | 1.23 | 1.31 | 1.32 | 1.31 |
| **geomean** | **0.98x** | **1.01x** | **1.24x** | **1.38x** | **1.48x** | **1.43x** | **2.42x** |

Python was not part of this run.

Raw numbers are committed as `bench_results_<machine>.csv`, `bench_langs_<machine>.csv` and `bench_build_<machine>.csv`, so several machines can be compared.

## Against clang

clang and OmogiScript both use LLVM, so this comparison leaves out the differences between gcc and LLVM. Same machine, December 2026: `clang -O3 -march=native` and `oms --make -O 3`, the two programs run alternately, best of 5, whole-process wall time. This was a separate session from the table above, so compare ratios, not milliseconds.

| Benchmark | C, clang (ms) | OmogiScript AOT (ms) | AOT / C |
|---|---|---|---|
| fib | 312 | 266 | 0.85 |
| sieve | 886 | 910 | 1.03 |
| nbody | 2431 | 2798 | 1.15 |
| spectral | 1487 | 1655 | 1.11 |
| fannkuch | 1899 | 1975 | 1.04 |
| trees | 7638 | 8935 | 1.17 |
| mandelbrot | 1145 | 1377 | 1.20 |
| matmul | 229 | 255 | 1.11 |
| collatz | 475 | 460 | 0.97 |
| sort | 772 | 830 | 1.08 |
| hash | 96 | 96 | 1.00 |
| queens | 185 | 182 | 0.98 |
| editdist | 334 | 395 | 1.18 |
| crc32 | 186 | 185 | 0.99 |
| **geomean** | | | **1.06x** |

## Threads, allocation and memory

The scaling and allocation tests, same machine, December 2026: best of 5, the two programs run alternately, whole-process wall time, peak working set. `par N` and `alloc` compare with C++ built by `clang++ -O3 -march=native`. This was a separate session, so compare ratios, not milliseconds.

| Test | clang (ms) | OmogiScript AOT (ms) | Ratio | clang peak MB | OmogiScript peak MB |
|---|---|---|---|---|---|
| par 1 | 284 | 275 | 0.97 | 5.3 | 4.2 |
| par 2 | 169 | 170 | 1.01 | 5.3 | 4.2 |
| par 4 | 127 | 106 | 0.83 | 5.3 | 4.2 |
| par 8 | 96 | 90 | 0.94 | 5.3 | 4.2 |
| alloc | 378 | 399 | 1.06 | 18.1 | 16.7 |

From 1 to 8 threads OmogiScript got 3.1x faster and C++ 3.0x. In the same run, peak memory on the 14 benchmarks above was the same as C's to 0.1 MB. Their time ratios against clang were highest on `nbody` (1.35x), `mandelbrot` (1.32x), `editdist` (1.19x) and `spectral` (1.16x), above the earlier clang run on some, so these rows vary between sessions or need a closer look.

## Rules for publishing a number

1. Run on a quiet machine, power plugged in, no other heavy programs.
2. Use the standard sizes, release/`-O3` builds, and at least 5 repetitions.
3. Publish the machine, OS, compiler versions and OmogiScript commit with the number.
4. Do not publish a result for a benchmark that printed `FAIL` or `WRONG`.
5. Do not copy numbers from another machine into this table.