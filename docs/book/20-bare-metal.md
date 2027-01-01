# Bare metal and UEFI

Your program can run with no operating system. There is no standard output, so you write to the hardware.

## A first board

A `board` block describes the chip's memory. Save this as `hi.oms`:

```omogiscript
board "rv32" { arch: "riscv32"; ram: 0x80000000, 16M; uart: 0x10000000; exit: 0x100000; }

function putc(c: u8) {
    let uart: volatile u8* = board.uart as volatile u8*;
    uart[0] = c;
}

function main() => int {
    putc(72);   // H
    putc(105);  // i
    putc(10);
    return 0;
}
```

Build it and run it in the QEMU emulator:

```
oms --board rv32 --make -o hi.elf --run hi.oms
```

```text
Hi
```

You need `ld.lld` and QEMU. `volatile` makes sure every write really reaches the device.

## UEFI applications

```
oms --target uefi --make -o out.efi file.oms
```

This needs `lld-link`. Add `--run` to boot the result in QEMU. The [mini OS](https://github.com/omogiscript/omogiscript/tree/main/examples/systems/mini_os) shows how far this goes, and [`examples/systems`](https://github.com/omogiscript/omogiscript/tree/main/examples/systems) has programs for other boards.

Next: [reference](reference.md).
