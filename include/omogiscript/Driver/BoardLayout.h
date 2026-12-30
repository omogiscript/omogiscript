// include/omogiscript/Driver/BoardLayout.h
#pragma once
#include <cstddef>
#include <cstdint>
#include <string>

// board "name" { ram: ORIGIN, SIZE;  uart: ADDRESS;  [flash: ORIGIN, SIZE;]  [stack: SIZE;]  [exit: ADDRESS;]
//                [header: WORD, ...;]  [uf2: FAMILY_ID;] [arch: "riscv32";]
//                [cpu: "NAME";]  [features: "rv32imac_zicsr" or "+zba,+zbb";] }
// A chip's memory map, from which the linker script is generated. `arch` is "riscv32" or "arm" (Cortex-M).
namespace Omogiscript::Boards {

// Records every board block in `source` and blanks it, keeping line and column numbers.
void take(std::string& source, const std::string& file);

// What a board says about the processor. A field the board does not give is empty.
struct Declared { std::string triple, cpu, features; };

// Read from the top-level boards before the lexer runs. With `name`, only that board counts.
// Boards inside a block (such as `target`) are ignored. Throws std::runtime_error.
Declared declaredTarget(const std::string& source, const std::string& name, const std::string& file);

// The same fields of the board that is linked, once every file has been read.
Declared selectedTarget(const std::string& name);

// What this build targets, for `board.x`: "riscv32", "riscv64", "arm" or "arm64"; empty when there is an OS.
// `name` is --board.
void setBuild(const std::string& arch, const std::string& name);

// `board.FIELD` read as a constant. `end` is just past the expression.
struct Constant {
    bool isString = false;
    std::string text;
    std::int64_t number = 0;
    std::size_t end = 0;
};

// True when `source` has a `board.FIELD` starting at `start`. Always false with an OS, or when the file
// declares its own `board` name. Throws std::runtime_error for a field that has no value.
bool constantAt(const std::string& source, std::size_t start, Constant& out);

// The script for `name`; an empty name means the only declared board, else QEMU "virt".
// `loadAddress` receives where the code is placed. Throws std::runtime_error.
std::string linkerScript(const std::string& name, unsigned long long& loadAddress, const std::string& arch);

// Converts a linked 32-bit ELF to UF2 with that board's family ID. Throws std::runtime_error.
void writeUf2(const std::string& name, const std::string& elfFile, const std::string& uf2File);

}
