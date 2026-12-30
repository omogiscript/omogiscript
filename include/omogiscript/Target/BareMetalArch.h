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

// Startup for RV64 (QEMU virt). The same as RV32, with 8-byte .init_array entries.
inline constexpr const char* kRiscv64Startup = R"(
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
  ld a0, 0(s0)
  jalr a0
  addi s0, s0, 8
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

// Startup for AArch64 at EL1 with the MMU off. `interrupt function IRQ_Handler()` receives IRQs;
// any other exception stops the machine.
inline constexpr const char* kArm64Startup = R"(
  .section .text.start,"ax",%progbits
  .globl _start
_start:
  mrs x0, mpidr_el1          // only the first core runs
  and x0, x0, #0xff
  cbnz x0, 9f
  ldr x0, =__stack_top
  mov sp, x0
  mov x0, #(3 << 20)         // allow FP and SIMD instructions
  msr cpacr_el1, x0
  ldr x0, =oms_vectors
  msr vbar_el1, x0
  isb
  ldr x0, =__data_load
  ldr x1, =__data_start
  ldr x2, =__data_end
1: cmp x1, x2
  b.hs 2f
  ldr w3, [x0], #4
  str w3, [x1], #4
  b 1b
2: ldr x1, =__bss_start
  ldr x2, =__bss_end
3: cmp x1, x2
  b.hs 4f
  str wzr, [x1], #4
  b 3b
4: ldr x19, =__init_array_start
  ldr x20, =__init_array_end
5: cmp x19, x20
  b.hs 6f
  ldr x0, [x19], #8
  blr x0
  b 5b
6: bl oms_main
  ldr x1, =__exit_reg
  cbz x1, 9f
  sxtw x0, w0                // semihosting SYS_EXIT; needs QEMU -semihosting or a debugger
  ldr x1, =0x20026
  stp x1, x0, [sp, #-16]!
  mov x1, sp
  mov w0, #0x18
  hlt #0xf000
9: wfi
  b 9b
  .ltorg
  .globl oms_default_irq   // used when the program has no IRQ_Handler
oms_default_irq:
  b oms_default_irq

  .section .text.vectors,"ax",%progbits
  .balign 2048
oms_vectors:
  .rept 5                    // entry 5 is an IRQ taken from EL1 with its own stack
  .balign 128
  b .
  .endr
  .balign 128
  b oms_irq
  .rept 10
  .balign 128
  b .
  .endr
oms_irq:
  sub sp, sp, #688
  stp x0, x1, [sp, #0]
  stp x2, x3, [sp, #16]
  stp x4, x5, [sp, #32]
  stp x6, x7, [sp, #48]
  stp x8, x9, [sp, #64]
  stp x10, x11, [sp, #80]
  stp x12, x13, [sp, #96]
  stp x14, x15, [sp, #112]
  stp x16, x17, [sp, #128]
  stp x18, x30, [sp, #144]
  mrs x0, fpsr
  mrs x1, fpcr
  stp x0, x1, [sp, #160]
  stp q0, q1, [sp, #176]
  stp q2, q3, [sp, #208]
  stp q4, q5, [sp, #240]
  stp q6, q7, [sp, #272]
  stp q8, q9, [sp, #304]
  stp q10, q11, [sp, #336]
  stp q12, q13, [sp, #368]
  stp q14, q15, [sp, #400]
  stp q16, q17, [sp, #432]
  stp q18, q19, [sp, #464]
  stp q20, q21, [sp, #496]
  stp q22, q23, [sp, #528]
  stp q24, q25, [sp, #560]
  stp q26, q27, [sp, #592]
  stp q28, q29, [sp, #624]
  stp q30, q31, [sp, #656]
  bl IRQ_Handler
  ldp q0, q1, [sp, #176]
  ldp q2, q3, [sp, #208]
  ldp q4, q5, [sp, #240]
  ldp q6, q7, [sp, #272]
  ldp q8, q9, [sp, #304]
  ldp q10, q11, [sp, #336]
  ldp q12, q13, [sp, #368]
  ldp q14, q15, [sp, #400]
  ldp q16, q17, [sp, #432]
  ldp q18, q19, [sp, #464]
  ldp q20, q21, [sp, #496]
  ldp q22, q23, [sp, #528]
  ldp q24, q25, [sp, #560]
  ldp q26, q27, [sp, #592]
  ldp q28, q29, [sp, #624]
  ldp q30, q31, [sp, #656]
  ldp x0, x1, [sp, #160]
  msr fpsr, x0
  msr fpcr, x1
  ldp x18, x30, [sp, #144]
  ldp x0, x1, [sp, #0]
  ldp x2, x3, [sp, #16]
  ldp x4, x5, [sp, #32]
  ldp x6, x7, [sp, #48]
  ldp x8, x9, [sp, #64]
  ldp x10, x11, [sp, #80]
  ldp x12, x13, [sp, #96]
  ldp x14, x15, [sp, #112]
  ldp x16, x17, [sp, #128]
  add sp, sp, #688
  eret

  .text
  .weak write
write:
  ldr x3, =__uart
  mov x4, #0
1: cmp x4, x2
  b.hs 2f
  ldrb w5, [x1, x4]
  strb w5, [x3]
  add x4, x4, #1
  b 1b
2: mov x0, x2
  ret
  .weak strlen
strlen:
  mov x1, x0
1: ldrb w2, [x1], #1
  cbnz w2, 1b
  sub x0, x1, x0
  sub x0, x0, #1
  ret
  .weak memcpy, memmove
memcpy:
memmove:
  cmp x0, x1
  b.hi 3f
  mov x3, #0
1: cmp x3, x2
  b.hs 2f
  ldrb w4, [x1, x3]
  strb w4, [x0, x3]
  add x3, x3, #1
  b 1b
2: ret
3: cbz x2, 2b
  sub x2, x2, #1
  ldrb w4, [x1, x2]
  strb w4, [x0, x2]
  b 3b
  .weak memset
memset:
  mov x3, #0
1: cmp x3, x2
  b.hs 2f
  strb w1, [x0, x3]
  add x3, x3, #1
  b 1b
2: ret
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

inline constexpr BareMetalArch kRiscv64 = {
    "riscv64", "generic-rv64", "+m,+a,+c,+zicsr,+zifencei", "lp64", "elf64lriscv",
    "machine", 4,
    kRiscv64Startup,
};

inline constexpr BareMetalArch kArm64 = {
    "arm64", "cortex-a53", "+strict-align",   // with the MMU off, unaligned accesses fault
    "aapcs", "aarch64elf",
    nullptr, 4,                   // the vector table saves registers: a handler is an ordinary function
    kArm64Startup,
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
    if (triple.getArch() == llvm::Triple::riscv32 && triple.getOS() == llvm::Triple::UnknownOS) return &kRiscv32;
    if (triple.getArch() == llvm::Triple::thumb && triple.getOS() == llvm::Triple::UnknownOS) return &kArm;
    if (triple.getArch() == llvm::Triple::riscv64 && triple.getOS() == llvm::Triple::UnknownOS) return &kRiscv64;
    if (triple.getArch() == llvm::Triple::aarch64 && triple.getOS() == llvm::Triple::UnknownOS) return &kArm64;
    return nullptr;
}

} // namespace Omogiscript
