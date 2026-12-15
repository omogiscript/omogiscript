#pragma once
// Storing or copying a large aggregate (a struct with a 16K-element array field) as one first-class LLVM value makes
// the optimizer split it into one operation per element: EarlyCSE folds a chain of `insertvalue`s and every step
// allocates a fresh constant array, so memory grows quadratically and the compiler runs out of it.
// These helpers emit memset / memmove instead for aggregates over kBigAggregateBytes.
#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/Instructions.h>
#include <llvm/IR/Constants.h>

namespace Omogiscript {

constexpr uint64_t kBigAggregateBytes = 1024;

// Returns true when it emitted the memset/memmove itself (the caller must then not emit a store).
inline bool storeBigAggregate(llvm::IRBuilder<>& b, llvm::Value* v, llvm::Value* ptr) {
    if (!v || !ptr || !v->getType()->isAggregateType() || !v->getType()->isSized() || !b.GetInsertBlock()) return false;
    const llvm::DataLayout& dl = b.GetInsertBlock()->getModule()->getDataLayout();
    const uint64_t n = dl.getTypeAllocSize(v->getType()).getFixedValue();
    if (n <= kBigAggregateBytes) return false;
    if (auto* c = llvm::dyn_cast<llvm::Constant>(v); c && c->isNullValue()) {
        b.CreateMemSet(ptr, b.getInt8(0), n, llvm::MaybeAlign(1));
        return true;
    }
    if (auto* ld = llvm::dyn_cast<llvm::LoadInst>(v); ld && !ld->isVolatile() && ld->hasOneUse() == false && ld->use_empty()) {
        if (ld->getPointerOperand()->stripPointerCasts() != ptr->stripPointerCasts())
            b.CreateMemMove(ptr, llvm::MaybeAlign(1), ld->getPointerOperand(), llvm::MaybeAlign(1), n);
        ld->eraseFromParent();
        return true;
    }
    return false;
}

} // namespace Omogiscript