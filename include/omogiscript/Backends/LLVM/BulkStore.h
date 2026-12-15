// include/omogiscript/Backends/LLVM/BulkStore.h
#pragma once
#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/Constants.h>
#include <llvm/IR/DataLayout.h>
#include <llvm/IR/Module.h>

namespace Omogiscript {

// Aggregates at or above this size never travel as first-class LLVM values.
constexpr uint64_t kBulkAggregateBytes = 256;

// A struct or array holding KBs of data (an emulator state with inline arrays, say) must not be loaded or stored as
// a first-class value: instruction selection splits it into one value per scalar element, which takes gigabytes of
// memory and ends in std::bad_alloc. This emits memset / memcpy instead.
//
// Handles: `v` is the zero constant of `ty` (memset), or `v` is a pointer to an object of type `ty` (memcpy).
// Returns true when it emitted the code, false when the caller should do the ordinary load/store.
inline bool emitBulkStore(llvm::IRBuilder<>& B, llvm::Value* v, llvm::Type* ty, llvm::Value* dest) {
    if (!v || !ty || !dest || !B.GetInsertBlock()) return false;
    if (!ty->isStructTy() && !ty->isArrayTy()) return false;
    if (!ty->isSized()) return false;
    const llvm::DataLayout& DL = B.GetInsertBlock()->getModule()->getDataLayout();
    const uint64_t size = DL.getTypeAllocSize(ty).getFixedValue();
    if (size < kBulkAggregateBytes) return false;
    const llvm::Align align = DL.getABITypeAlign(ty);

    if (v->getType() == ty) {
        auto* c = llvm::dyn_cast<llvm::Constant>(v);
        if (c && c->isNullValue()) {
            B.CreateMemSet(dest, B.getInt8(0), size, align);
            return true;
        }
        return false;
    }
    if (v->getType()->isPointerTy() && !llvm::isa<llvm::ConstantPointerNull>(v)) {
        B.CreateMemCpy(dest, align, v, align, size);
        return true;
    }
    return false;
}

} // namespace Omogiscript
