#pragma once
#include <llvm/TargetParser/Triple.h>

namespace Omogiscript {

// Everything the compiler needs to know about an architecture it can build for without an OS.
// A new one is added here, not as more triple checks in the engine.
struct BareMetalArch {
    const char* name;
    const char* cpu;
    const char* features;
    const char* abi;
    const char* lldEmulation;     // ld.lld -m
    const char* interruptKind;    // value of LLVM's "interrupt" function attribute
    unsigned    interruptAlign;
    const char* startup;          // _start and the few C functions generated code calls, when there is no SDK
};

// Startup for RV32 (RP2350 Hazard3, QEMU virt).
inline constexpr const char* kRiscv32Startup = R"(
  .section .text.start,"ax",@progbits
  .globl _start
_start:
  la sp, __stack_top
  la a0, __data_load
  la a1, __data_start
  la a2, __data_end
1: bgeu a1, a2, 2f
  lw a3, 0(a0)
  sw a3, 0(a1)
  addi a0, a0, 4
  addi a1, a1, 4
  j 1b
2: la a1, __bss_start
  la a2, __bss_end
3: bgeu a1, a2, 4f
  sw zero, 0(a1)
  addi a1, a1, 4
  j 3b
4: la s0, __init_array_start
  la s1, __init_array_end
5: bgeu s0, s1, 6f
  lw a0, 0(s0)
  jalr a0
  addi s0, s0, 4
  j 5b
6: call oms_main
  la a1, __exit_reg
  beqz a1, 7f
  li a2, 0x5555
  beqz a0, 8f
  slli a2, a0, 16
  li a3, 0x3333
  or a2, a2, a3
8: sw a2, 0(a1)
7: wfi
  j 7b
  .text
  .weak write
write:
  la a3, __uart
  mv a4, a2
1: beqz a4, 2f
  lbu a5, 0(a1)
  sb a5, 0(a3)
  addi a1, a1, 1
  addi a4, a4, -1
  j 1b
2: mv a0, a2
  ret
  .weak strlen
strlen:
  mv a1, a0
1: lbu a2, 0(a1)
  beqz a2, 2f
  addi a1, a1, 1
  j 1b
2: sub a0, a1, a0
  ret
  .weak memcpy
  .weak memmove
memcpy:
memmove:
  bgtu a0, a1, 3f
  mv a3, a0
1: beqz a2, 2f
  lbu a4, 0(a1)
  sb a4, 0(a3)
  addi a1, a1, 1
  addi a3, a3, 1
  addi a2, a2, -1
  j 1b
2: ret
3: beqz a2, 2b
  addi a2, a2, -1
  add a3, a1, a2
  lbu a4, 0(a3)
  add a3, a0, a2
  sb a4, 0(a3)
  j 3b
  .weak memset
memset:
  mv a3, a0
1: beqz a2, 2f
  sb a1, 0(a3)
  addi a3, a3, 1
  addi a2, a2, -1
  j 1b
2: ret
)";

inline constexpr BareMetalArch kRiscv32 = {
    "riscv32", "generic-rv32", "+m,+a,+c,+zicsr,+zifencei", "ilp32", "elf32lriscv",
    "machine", 4,                 // mtvec needs a 4-byte aligned address
    kRiscv32Startup,
};

// The description for `triple`, or null if it is not a bare-metal architecture.
inline const BareMetalArch* bareMetalArch(const llvm::Triple& triple) {
    return triple.getArch() == llvm::Triple::riscv32 ? &kRiscv32 : nullptr;
}

} // namespace Omogiscript
