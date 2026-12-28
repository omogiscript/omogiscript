#pragma once
#include <omogiscript/Backends/LLVM/LLVMExternalFunctionResolver.h>
#include <omogiscript/Backends/LLVM/ExternalFunctionResolvers/DynamicLibraryLLVMResolver.h>

// Generic dynamic library resolver (cross-platform)
namespace Omogiscript {
class DynamicLibraryResolver : public ExternalFunctionResolver {
public:
    DynamicLibraryResolver(const std::string& libPath);
    llvm::Function* resolve(IRGenerator& generator, const std::string& name, 
                          llvm::FunctionType* funcType, LinkDependencies& deps) override;
    // Loads the library now; otherwise the first resolve() does. Safe to call twice.
    void load();
    
    static std::string normalizePath(const std::string& path);

private:
    std::string libPath_;
    llvm::sys::DynamicLibrary dynLib;
    bool loadAttempted_ = false;
};

} // namespace Omogiscript
