// Removes the error-flag check after calls that can never leave __omogi_err_flag set.
// Run on the complete module, after all IR generation and before optimization.
//
// IRGenTry.cpp leaves three marks:
//   omogi.checked  on a call that has a check after it
//   omogi.errcheck on that check's branch (successor 0 = propagate, 1 = continue)
//   omogi.reraise  on a flag store that only passes on an error which was already in flight
#pragma once
#include <llvm/ADT/SmallPtrSet.h>
#include <llvm/ADT/SmallVector.h>
#include <llvm/IR/InstrTypes.h>
#include <llvm/IR/Constants.h>
#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/Instructions.h>
#include <llvm/IR/Module.h>
#include <llvm/Transforms/Utils/Local.h>

namespace Omogiscript {

struct ErrorCheckStats { unsigned removed = 0, total = 0; };

inline ErrorCheckStats elideErrorChecks(llvm::Module& module) {
    ErrorCheckStats stats;
    llvm::GlobalVariable* flag = module.getNamedGlobal("__omogi_err_flag");
    if (!flag) return stats;

    llvm::SmallPtrSet<const llvm::Function*, 32> raisers;

    // Can this call leave the flag set? Unknown targets (indirect, inline asm, external, replaceable) can:
    // even a C function may call back into code that throws.
    auto mayRaise = [&](const llvm::CallBase& call) {
        const auto* callee = llvm::dyn_cast<llvm::Function>(call.getCalledOperand()->stripPointerCasts());
        if (!callee) return true;
        if (callee->isIntrinsic()) return false;
        if (callee->isDeclaration() || callee->isInterposable()) return true;
        return raisers.contains(callee);
    };

    // A function is a raiser if it starts an error itself or calls anything that may raise. Repeat until stable.
    for (bool changed = true; changed;) {
        changed = false;
        for (const llvm::Function& f : module) {
            if (f.isDeclaration() || raisers.contains(&f)) continue;
            bool raises = false;
            for (const llvm::BasicBlock& block : f) {
                for (const llvm::Instruction& inst : block) {
                    if (const auto* store = llvm::dyn_cast<llvm::StoreInst>(&inst)) {
                        if (store->getPointerOperand() != flag || store->getMetadata("omogi.reraise")) continue;
                        const auto* value = llvm::dyn_cast<llvm::ConstantInt>(store->getValueOperand());
                        raises = !value || !value->isZero();
                    } else if (const auto* call = llvm::dyn_cast<llvm::CallBase>(&inst)) {
                        raises = mayRaise(*call);
                    }
                    if (raises) break;
                }
                if (raises) break;
            }
            if (raises) { raisers.insert(&f); changed = true; }
        }
    }

    for (llvm::Function& f : module) {
        if (f.isDeclaration()) continue;

        llvm::SmallVector<llvm::Instruction*, 16> removable;
        // Some calls (destructors, for one) have no check of their own. If such a call can raise, a later check
        // in this function is what notices it, so keep them all.
        bool uncheckedRaise = false;
        for (llvm::BasicBlock& block : f) {
            for (llvm::Instruction& inst : block) {
                auto* call = llvm::dyn_cast<llvm::CallInst>(&inst);
                if (!call || call->getMetadata("omogi.checked")) continue;
                const auto* callee = llvm::dyn_cast<llvm::Function>(call->getCalledOperand()->stripPointerCasts());
                // Plain external calls are left out: runtime-check failure paths call printf and exit.
                if (callee && callee->isDeclaration()) continue;
                if (mayRaise(*call)) uncheckedRaise = true;
            }
        }

        for (llvm::BasicBlock& block : f) {
            llvm::Instruction* branch = block.getTerminator();   // a conditional branch when marked
            if (!branch || branch->getNumSuccessors() != 2 || !branch->getMetadata("omogi.errcheck")) continue;
            ++stats.total;
            if (uncheckedRaise) continue;
            // The checked call is the closest call above the branch.
            for (llvm::Instruction* prev = branch->getPrevNode(); prev; prev = prev->getPrevNode()) {
                if (auto* call = llvm::dyn_cast<llvm::CallInst>(prev)) {
                    if (call->getMetadata("omogi.checked") && !mayRaise(*call)) removable.push_back(branch);
                    break;
                }
            }
        }

        for (llvm::Instruction* branch : removable) {
            llvm::Value* condition = branch->getOperand(0);
            llvm::BasicBlock* propagate = branch->getSuccessor(0);
            llvm::BasicBlock* cont = branch->getSuccessor(1);
            propagate->removePredecessor(branch->getParent());
            llvm::IRBuilder<> builder(branch);   // takes over the debug location too
            builder.CreateBr(cont);
            branch->eraseFromParent();
            llvm::RecursivelyDeleteTriviallyDeadInstructions(condition);
            ++stats.removed;
        }
        if (!removable.empty()) llvm::removeUnreachableBlocks(f);
    }
    return stats;
}

} // namespace Omogiscript
