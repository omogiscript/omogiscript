#pragma once

#include <llvm/ADT/SmallString.h>
#include <llvm/Bitcode/BitcodeReader.h>
#include <llvm/Bitcode/BitcodeWriter.h>
#include <llvm/Config/llvm-config.h>
#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/LegacyPassManager.h>
#include <llvm/IR/Module.h>
#include <llvm/MC/TargetRegistry.h>
#include <llvm/Support/FileSystem.h>
#include <llvm/Support/raw_ostream.h>
#include <llvm/Target/TargetMachine.h>
#include <llvm/Transforms/Utils/SplitModule.h>

#include <algorithm>
#include <cstdlib>
#include <iterator>
#include <memory>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace Omogiscript {

// How many object files to split `module` into. 1 means "do not split".
// OMOGISCRIPT_CODEGEN_THREADS overrides the choice (1 turns splitting off).
inline unsigned codegenPartCount(const llvm::Module& module) {
    if (!module.getModuleInlineAsm().empty()) return 1;   // every part would define the asm symbols again
    if (const char* env = std::getenv("OMOGISCRIPT_CODEGEN_THREADS"))
        return static_cast<unsigned>(std::clamp(std::atoi(env), 1, 64));
    if (std::distance(module.begin(), module.end()) < 200) return 1;   // too small to be worth it
    return std::clamp(std::thread::hardware_concurrency(), 1u, 8u);
}

// Generates machine code for `module` on `parts` threads. Returns the object files written; the first is
// `firstPath`. The module is changed by this and must not be used to emit anything else afterwards.
inline std::vector<std::string> emitObjectsInParallel(llvm::Module& module, const llvm::TargetMachine& tm,
                                                      const std::string& firstPath, unsigned parts) {
    // Splitting turns file-local symbols into global (hidden) ones so the parts can reach each other.
    // Prefix them first, so that none can clash with a C library or runtime symbol of the same name.
    for (llvm::GlobalValue& value : module.global_values()) {
        if (!value.hasLocalLinkage() || !value.hasName() || value.getName().starts_with("llvm.")) continue;
        if (const auto* object = llvm::dyn_cast<llvm::GlobalObject>(&value); object && object->hasComdat()) continue;
        value.setName("__os." + value.getName().str());
    }

    std::vector<std::string> paths;
    std::vector<std::unique_ptr<llvm::raw_fd_ostream>> files;
    for (unsigned i = 0; i < parts; ++i) {
        paths.push_back(i == 0 ? firstPath : firstPath + "." + std::to_string(i) + ".o");
        std::error_code ec;
        files.push_back(std::make_unique<llvm::raw_fd_ostream>(paths.back(), ec, llvm::sys::fs::OF_None));
        if (ec) throw std::runtime_error("Failed to open output file: " + ec.message());
    }

    // Each thread needs its own TargetMachine, configured like the one we were given.
    const auto factory = [&tm]() {
#if LLVM_VERSION_MAJOR >= 21
        const auto& triple = tm.getTargetTriple();
#else
        const std::string triple = tm.getTargetTriple().str();
#endif
        return std::unique_ptr<llvm::TargetMachine>(tm.getTarget().createTargetMachine(
            triple, tm.getTargetCPU(), tm.getTargetFeatureString(), tm.Options,
            tm.getRelocationModel(), tm.getCodeModel(), tm.getOptLevel()));
    };
    // LLVM contexts are not thread safe, so each part travels to its thread as bitcode.
    std::vector<llvm::SmallString<0>> bitcode;
    llvm::SplitModule(module, parts, [&bitcode](std::unique_ptr<llvm::Module> part) {
        llvm::raw_svector_ostream out(bitcode.emplace_back());
        llvm::WriteBitcodeToFile(*part, out);
    }, /*PreserveLocals=*/false);

    std::vector<std::string> errors(bitcode.size());
    const auto emit = [&](size_t i) {
        llvm::LLVMContext context;
        auto part = llvm::parseBitcodeFile(
            llvm::MemoryBufferRef(llvm::StringRef(bitcode[i].data(), bitcode[i].size()), "part"), context);
        if (!part) { errors[i] = llvm::toString(part.takeError()); return; }
        const auto machine = factory();
        llvm::legacy::PassManager passes;
        if (!machine || machine->addPassesToEmitFile(passes, *files[i], nullptr, llvm::CodeGenFileType::ObjectFile)) {
            errors[i] = "The target machine cannot emit an object file";
            return;
        }
        passes.run(**part);
        files[i]->flush();
    };
    {
        std::vector<std::thread> threads;
        for (size_t i = 1; i < bitcode.size(); ++i) threads.emplace_back(emit, i);
        emit(0);
        for (auto& thread : threads) thread.join();
    }
    for (const auto& error : errors)
        if (!error.empty()) throw std::runtime_error(error);
    return paths;
}

}  // namespace Omogiscript
