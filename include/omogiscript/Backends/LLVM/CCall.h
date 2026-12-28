#pragma once
#include <vector>
#include <llvm/IR/DerivedTypes.h>
#include <llvm/IR/IRBuilder.h>

// `extern fn(...) => R`: a pointer to a function that follows the C ABI. Its LLVM function type carries a
// trailing marker parameter, so the fact travels with the type through variables, fields and arrays.
namespace Omogiscript {

llvm::Type* cMarkerType(llvm::LLVMContext& context);
// Removes the marker from `type`; true when it was there.
bool stripCMarker(llvm::FunctionType*& type);
// Calls the C function at `pointer`, whose signature (without marker) is `type`.
llvm::CallInst* emitCCall(llvm::IRBuilder<>& b, llvm::FunctionType* type, llvm::Value* pointer,
                          std::vector<llvm::Value*> args);
// What C code may call for the OmogiScript function `fn`: `fn` itself unless structs are involved.
llvm::Function* cCallbackThunk(llvm::Function* fn);
// OmogiScript functions among the arguments of a C call are replaced by their thunks, whether named directly
// or only known at run time (held in a variable, field or parameter).
void useCallbackThunks(llvm::IRBuilder<>& b, std::vector<llvm::Value*>& args);

} // namespace Omogiscript
