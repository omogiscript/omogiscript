#include <omogiscript/Backends/LLVM/IRGenerator.h>
#include <llvm/IR/Intrinsics.h>

namespace Omogiscript {
// Nullable<T> is lowered as an unnamed literal struct { i1 hasValue, T value } (see resolveLLVMType).
// Named structs (user types such as Stats) are never nullables, even if their first field is a bool.
bool IRGenerator::isNullableStruct(llvm::Type* type) {
    if (!type) return false;
    if (auto* structType = llvm::dyn_cast<llvm::StructType>(type)) {
        return !structType->hasName() &&
               structType->getNumElements() == 2 &&
               structType->getElementType(0)->isIntegerTy(1);
    }
    return false;
}

void IRGenerator::emitRuntimeCheck(llvm::Value* ok, const std::string& what, const FileSpan& span) {
    llvm::Function* fn = Builder->GetInsertBlock()->getParent();
    llvm::Module* mod = fn->getParent();
    llvm::LLVMContext& ctx = Builder->getContext();
    auto* okBB = llvm::BasicBlock::Create(ctx, "check.ok", fn);
    auto* failBB = llvm::BasicBlock::Create(ctx, "check.fail", fn);
    Builder->CreateCondBr(ok, okBB, failBB);
    Builder->SetInsertPoint(failBB);
    if (configs.uefi || configs.isBareMetal()) {
        Builder->CreateIntrinsic(llvm::Intrinsic::trap, llvm::ArrayRef<llvm::Value*>());
    } else {
        const std::string where = what + " at " + std::string(span.start.filePath) + ":" +
                                  std::to_string(span.start.line);
        emitCatchableFailure(where);
        llvm::Type* ptrTy = Builder->getPtrTy();
        llvm::Type* i32Ty = Builder->getInt32Ty();
        auto flushFn = mod->getOrInsertFunction("fflush", llvm::FunctionType::get(i32Ty, {ptrTy}, false));
        auto putsFn = mod->getOrInsertFunction("puts", llvm::FunctionType::get(i32Ty, {ptrTy}, false));
        auto exitFn = mod->getOrInsertFunction("exit", llvm::FunctionType::get(Builder->getVoidTy(), {i32Ty}, false));
        const std::string msg = "error: " + where;
        Builder->CreateCall(flushFn, {llvm::ConstantPointerNull::get(llvm::cast<llvm::PointerType>(ptrTy))});
        Builder->CreateCall(putsFn, {Builder->CreateGlobalString(msg, "check.msg")});
        Builder->CreateCall(exitFn, {Builder->getInt32(1)});
    }
    Builder->CreateUnreachable();
    Builder->SetInsertPoint(okBB);
}

// `opt.value`: the payload of a Nullable. An EMPTY optional aborts: the program flushes stdout, prints a message and
// exits with code 1 (it used to read the payload slot and silently give 0). Read an optional that may be empty with
// `valueOr(d)`, `??` or after an `!= null` check. A freestanding target (UEFI, bare metal) has no C runtime to call, so it traps.
llvm::Value* IRGenerator::createNullableValue(llvm::Value* opt) {
    if (!opt || !isNullableStruct(opt->getType())) {
        console.reportError(Console::TYPE_ERROR, ".value used on a non-optional value", FileSpan{});
        return nullptr;
    }
    llvm::Value* has = Builder->CreateExtractValue(opt, {0}, "nullable_has");
    llvm::Function* fn = Builder->GetInsertBlock()->getParent();
    llvm::Module* mod = fn->getParent();
    llvm::LLVMContext& ctx = Builder->getContext();
    auto* okBB = llvm::BasicBlock::Create(ctx, "nullable_ok", fn);
    auto* emptyBB = llvm::BasicBlock::Create(ctx, "nullable_empty", fn);
    Builder->CreateCondBr(has, okBB, emptyBB);

    Builder->SetInsertPoint(emptyBB);
    if (configs.uefi || configs.isBareMetal()) {
        Builder->CreateIntrinsic(llvm::Intrinsic::trap, llvm::ArrayRef<llvm::Value*>());
    } else {
        emitCatchableFailure(".value read on an empty optional");
        llvm::Type* ptrTy = Builder->getPtrTy();
        llvm::Type* i32Ty = Builder->getInt32Ty();
        auto flushFn = mod->getOrInsertFunction("fflush", llvm::FunctionType::get(i32Ty, {ptrTy}, false));
        auto putsFn = mod->getOrInsertFunction("puts", llvm::FunctionType::get(i32Ty, {ptrTy}, false));
        auto exitFn = mod->getOrInsertFunction("exit", llvm::FunctionType::get(Builder->getVoidTy(), {i32Ty}, false));
        Builder->CreateCall(flushFn, {llvm::ConstantPointerNull::get(llvm::cast<llvm::PointerType>(ptrTy))});
        Builder->CreateCall(putsFn, {Builder->CreateGlobalString("error: .value read on an empty optional (check != null, or use valueOr)", "nullable_empty_msg")});
        Builder->CreateCall(exitFn, {Builder->getInt32(1)});
    }
    Builder->CreateUnreachable();

    Builder->SetInsertPoint(okBB);
    return Builder->CreateExtractValue(opt, {1}, "nullable_value");
}

// `opt.valueOr(d)`: the payload when hasValue, else `d`, which only runs then.
llvm::Value* IRGenerator::createNullableValueOr(llvm::Value* opt, const std::function<llvm::Value*()>& emitFallback) {
    if (!opt || !isNullableStruct(opt->getType())) {
        console.reportError(Console::TYPE_ERROR, ".valueOr used on a non-optional value", FileSpan{});
        return nullptr;
    }
    llvm::Value* has = Builder->CreateExtractValue(opt, {0}, "nullable_has");
    llvm::Value* val = Builder->CreateExtractValue(opt, {1}, "nullable_value");

    llvm::Function* fn = Builder->GetInsertBlock()->getParent();
    llvm::BasicBlock* hasEnd = Builder->GetInsertBlock();
    llvm::BasicBlock* emptyBB = llvm::BasicBlock::Create(*Context, "or.empty", fn);
    llvm::BasicBlock* mergeBB = llvm::BasicBlock::Create(*Context, "or.merge", fn);
    Builder->CreateCondBr(has, mergeBB, emptyBB);

    Builder->SetInsertPoint(emptyBB);
    llvm::Value* fallback = emitFallback();
    llvm::Value* alt = fallback ? generateCast(fallback, val->getType()) : nullptr;
    if (!alt) return nullptr;
    llvm::BasicBlock* emptyEnd = Builder->GetInsertBlock();   // the fallback may have opened blocks
    Builder->CreateBr(mergeBB);

    Builder->SetInsertPoint(mergeBB);
    llvm::PHINode* phi = Builder->CreatePHI(val->getType(), 2, "nullable_or");
    phi->addIncoming(val, hasEnd);
    phi->addIncoming(alt, emptyEnd);
    return phi;
}

} // namespace Omogiscript