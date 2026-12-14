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
    
private:
    std::string libPath_;
    llvm::sys::DynamicLibrary dynLib;
    static std::string normalizePath(const std::string& path);
};

} // namespace Omogiscript
