# Freestanding and cross-compilation plan

## Goal

OmogiScript builds for any target its LLVM backend supports, from hosted desktops down to a microcontroller with a few kilobytes of RAM, and links nothing the program did not ask for.

"Every target" is a direction. A target counts as **supported** only when CI builds it and runs a test on it (hardware or emulator).

## Where we are

- Architectures listed: x86_64, arm64, x86_32, arm32, riscv64, wasm32, wasm64.
- OS targets: hosted systems, wasm, and `--target uefi` as the one freestanding case.
- A Linux hello world links libc, libm, libstdc++ and libgcc_s.
- `standard/1/fs.oms` has only a Win32 backend on desktop.
- A `linkerScript` config field exists. Whether it works is unverified.

## Rules

1. Freestanding is never silently hosted. A missing feature is a compile error.
2. No hidden allocation, no hidden libc calls, no hidden global constructors.
3. The user can replace the entry point, panic handler and allocator.
4. Each phase ends with a CI test.

## Phase 0: Know what gets emitted

- List every symbol the backend references by itself, including the error flag, `__top_level__`, the `write` calls and TLS.
- Decide for each: remove, make optional, or route through a user hook.
- Define how errors, `try`, closures, strings and top-level code behave with no runtime.

**Done when:** an empty program's object file has no undefined symbols.

## Phase 1: Bare target and build controls

- `--target none` with `--target-arch`, or full LLVM triples.
- `--cpu`, `--features`, `--float-abi`, `--code-model`, `--relocation-model`.
- `--no-red-zone`, `--no-simd`.
- `--linker-script`, `--entry`, `--nostdlib`, using `lld`.
- Sections, weak symbols, volatile, inline assembly and `naked`/`interrupt` functions checked per architecture.
- Provide `memcpy`, `memmove`, `memset`, `memcmp` and the needed compiler builtins (LLVM's compiler-rt).

**Done when:** a freestanding object builds for x86_64, arm64 and riscv64.

## Phase 2: Split the standard library

| Layer | Contents | Needs |
|---|---|---|
| `core` | integer maths, slices, fixed arrays, string views, atomics where available | nothing |
| `alloc` | lists, maps, owned strings | a user allocator |
| `std` | console, files, threads, network, windows | an operating system |

- Importing a layer the target cannot support is a compile error naming the module.
- A `platform` module per target holds the OS-specific code.

**Done when:** all of `core` builds for `none` with no undefined symbols.

## Phase 3: First real machines (in QEMU)

1. x86_64 kernel booted by GRUB: Multiboot2 header, the switch from 32-bit protected mode to long mode, stack, serial output.
2. RISC-V 64 `virt` board: entry, `.bss` clear, UART output.
3. Cortex-M board: Thumb targets, vector table, `.data` copy, `.bss` clear, timer interrupt.

**Done when:** each prints a line in CI and exits or times out predictably.

## Phase 4: Kernel features

- Interrupt tables and handlers, paging helpers, port and memory-mapped I/O, memory barriers.
- A small example kernel with an allocator and a timer. Monolithic or microkernel design is the example's choice, not the compiler's.

## Phase 5: Widen targets

- Candidates: thumbv6m/v7m/v7em, riscv32, BIOS boot (needs 16-bit assembly), AArch64 boards.
- Later, only with demand: AVR, MSP430, Xtensa, MIPS, PowerPC. Check that your LLVM build includes each backend. 8 and 16-bit chips will test every assumption about integer and pointer width.

## Support tiers

| Tier | Meaning |
|---|---|
| 1 | built and tested on every commit, release binaries |
| 2 | built in CI, tests not guaranteed |
| 3 | accepted by the compiler, untested |

## First three tasks

1. Build an empty program for UEFI and x86_64 Linux and record every undefined symbol.
2. Add `--target none` for x86_64, emitting an object file only.
3. Add a CI check that fails if that object has undefined symbols.
