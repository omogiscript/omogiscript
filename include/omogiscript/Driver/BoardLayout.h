#pragma once
#include <string>

// board "name" { ram: ORIGIN, SIZE;  uart: ADDRESS;  [flash: ORIGIN, SIZE;]  [stack: SIZE;]  [exit: ADDRESS;]
//                [header: WORD, ...;]  [uf2: FAMILY_ID;] }
// A chip's memory map, from which the riscv32 linker script is generated.
namespace Omogiscript::Boards {

// Records every board block in `source` and blanks it, keeping line and column numbers.
void take(std::string& source, const std::string& file);

// The script for `name`; an empty name means the only declared board, else QEMU "virt".
// `loadAddress` receives where the code is placed. Throws std::runtime_error.
std::string linkerScript(const std::string& name, unsigned long long& loadAddress);

// Converts a linked 32-bit ELF to UF2 with that board's family ID. Throws std::runtime_error.
void writeUf2(const std::string& name, const std::string& elfFile, const std::string& uf2File);

}
