#pragma once
#include <llvm/TargetParser/Triple.h>
#include <string>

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

// Startup for Cortex-M (ARMv7-M and later). The CPU loads the stack pointer and reset address from the
// vector table. A handler is an `interrupt` function with the table's name; the rest stop in place.
inline constexpr const char* kArmStartup = R"(
  .syntax unified
  .section .vectors,"a",%progbits
  .word __stack_top
  .word _start
  .word NMI_Handler, HardFault_Handler, MemManage_Handler, BusFault_Handler, UsageFault_Handler
  .word 0, 0, 0, 0
  .word SVC_Handler, DebugMon_Handler
  .word 0
  .word PendSV_Handler, SysTick_Handler
  .section .text.start,"ax",%progbits
  .thumb
  .globl _start
  .thumb_func
  .type _start,%function
_start:
  ldr r0, =__data_load
  ldr r1, =__data_start
  ldr r2, =__data_end
1: cmp r1, r2
  bhs 2f
  ldr r3, [r0], #4
  str r3, [r1], #4
  b 1b
2: ldr r1, =__bss_start
  ldr r2, =__bss_end
  movs r3, #0
3: cmp r1, r2
  bhs 4f
  str r3, [r1], #4
  b 3b
4: ldr r4, =__init_array_start
  ldr r5, =__init_array_end
5: cmp r4, r5
  bhs 6f
  ldr r0, [r4], #4
  blx r0
  b 5b
6: bl oms_main
  ldr r1, =__exit_reg
  cbz r1, 7f
  ldr r1, =exit_block      @ semihosting SYS_EXIT_EXTENDED; needs QEMU -semihosting or a debugger
  str r0, [r1, #4]
  movs r0, #0x20
  bkpt 0xab
7: wfi
  b 7b
  .ltorg
  .thumb_func
  .globl Default_Handler
  .type Default_Handler,%function
Default_Handler:
  b Default_Handler
  .data
  .align 2
exit_block:
  .word 0x20026, 0
  .text
  .weak write
  .thumb_func
  .type write,%function
write:
  ldr r3, =__uart
  movs r0, #0
1: cmp r0, r2
  bhs 2f
  ldrb r12, [r1, r0]
  strb r12, [r3]
  adds r0, #1
  b 1b
2: bx lr
  .weak strlen
  .thumb_func
  .type strlen,%function
strlen:
  mov r1, r0
1: ldrb r2, [r1], #1
  cmp r2, #0
  bne 1b
  subs r0, r1, r0
  subs r0, #1
  bx lr
  .weak memcpy, memmove, __aeabi_memcpy, __aeabi_memcpy4, __aeabi_memcpy8
  .weak __aeabi_memmove, __aeabi_memmove4, __aeabi_memmove8
  .thumb_func
  .type memcpy,%function
  .type memmove,%function
  .type __aeabi_memcpy,%function
  .type __aeabi_memcpy4,%function
  .type __aeabi_memcpy8,%function
  .type __aeabi_memmove,%function
  .type __aeabi_memmove4,%function
  .type __aeabi_memmove8,%function
memcpy:
memmove:
__aeabi_memcpy:
__aeabi_memcpy4:
__aeabi_memcpy8:
__aeabi_memmove:
__aeabi_memmove4:
__aeabi_memmove8:
  cmp r0, r1
  bhi 3f
  movs r3, #0
1: cmp r3, r2
  bhs 2f
  ldrb r12, [r1, r3]
  strb r12, [r0, r3]
  adds r3, #1
  b 1b
2: bx lr
3: cmp r2, #0
  beq 2b
  subs r2, #1
  ldrb r12, [r1, r2]
  strb r12, [r0, r2]
  b 3b
  @ memset(dest, value, count), but __aeabi_memset(dest, count, value)
  .weak __aeabi_memclr, __aeabi_memclr4, __aeabi_memclr8
  .thumb_func
  .type __aeabi_memclr,%function
  .type __aeabi_memclr4,%function
  .type __aeabi_memclr8,%function
__aeabi_memclr:
__aeabi_memclr4:
__aeabi_memclr8:
  movs r2, #0
  .weak __aeabi_memset, __aeabi_memset4, __aeabi_memset8
  .thumb_func
  .type __aeabi_memset,%function
  .type __aeabi_memset4,%function
  .type __aeabi_memset8,%function
__aeabi_memset:
__aeabi_memset4:
__aeabi_memset8:
  mov r3, r1
  mov r1, r2
  mov r2, r3
  .weak memset
  .thumb_func
  .type memset,%function
memset:
  movs r3, #0
1: cmp r3, r2
  bhs 2f
  strb r1, [r0, r3]
  adds r3, #1
  b 1b
2: bx lr
  .ltorg
)";

inline constexpr BareMetalArch kRiscv32 = {
    "riscv32", "generic-rv32", "+m,+a,+c,+zicsr,+zifencei", "ilp32", "elf32lriscv",
    "machine", 4,                 // mtvec needs a 4-byte aligned address
    kRiscv32Startup,
};

inline constexpr BareMetalArch kArm = {
    "arm", "cortex-m3", "", "aapcs", "armelf",
    nullptr, 4,                   // the CPU saves registers itself: a handler is an ordinary function
    kArmStartup,
};

// A board's "+x,-y" list adds to the defaults; an ISA string (converted to start with "+i" or a letter) replaces them.
inline std::string bareMetalFeatures(const BareMetalArch& arch, const std::string& board) {
    const std::string defaults = arch.features;
    if (board.empty()) return defaults;
    if (board.front() == '=') return board.substr(1);
    return defaults.empty() ? board : defaults + "," + board;
}

// The description for `triple`, or null if it is not a bare-metal architecture.
inline const BareMetalArch* bareMetalArch(const llvm::Triple& triple) {
    if (triple.getArch() == llvm::Triple::riscv32) return &kRiscv32;
    if (triple.getArch() == llvm::Triple::thumb && triple.getOS() == llvm::Triple::UnknownOS) return &kArm;
    return nullptr;
}

} // namespace Omogiscript
