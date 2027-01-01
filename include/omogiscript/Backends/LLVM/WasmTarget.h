// include/omogiscript/Backends/LLVM/WasmTarget.h
//
// What a WebAssembly (wasm32-wasip1) build needs on top of the ordinary code generation:
// matching the C library's 32-bit ABI, naming main the way the startup code expects, and linking.
#pragma once
#include <llvm/IR/Module.h>
#include <string>
#include <vector>

namespace Omogiscript {

// Externs and compiler-made calls describe C functions with 64-bit sizes (u64). In wasm32, size_t and long
// are 32 bits, and WebAssembly checks signatures exactly, so each mismatched call is converted here.
// `renameMain` gives main() the name wasi-libc's startup code calls.
// Returns true when the program creates threads (it must then be built for shared memory).
bool lowerModuleForWasm(llvm::Module& module, bool renameMain);

// Links `objFile` with wasi-libc into `outFile`. `sdk` is a wasi-sdk folder. An empty `entry` builds a
// command (runs main); otherwise a reactor that exports `entry`. Throws CompilationFailed.
void linkWasm(const std::string& sdk, const std::string& objFile, const std::string& outFile,
              const std::string& entry, const std::vector<std::string>& linkerFlags, bool threads,
              const std::string& zlibDir);

} // namespace Omogiscript
