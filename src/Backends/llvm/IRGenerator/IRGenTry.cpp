// src/Backends/llvm/IRGenerator/IRGenTry.cpp
// try / catch / throw: see the "try / throw" section of IRGenerator.h for the model.
#include <omogiscript/Backends/LLVM/IRGenerator.h>
#include <omogiscript/Expressions/BlockExpression.h>
#include <omogiscript/Expressions/TryExpression.h>
#include <cstdint>

namespace Omogiscript {

// Class name -> name of its base class (IRGeneratorObjects.cpp). Used to let `catch (e: Base)` match a thrown Derived.
std::unordered_map<std::string, std::string>& classBaseNames();

namespace {

constexpr uint64_t kErrorBufferSize = 256;  // inline payload buffer; larger values are a compile error for now

// A catch clause matches on the type name the throw side and the catch side both get from Type::getName().
// Comparing a 64-bit FNV-1a hash of that name keeps the runtime check a single integer compare and works across
// modules (no string pointers to unify). A collision between two different type names is theoretically possible.
uint64_t errorTypeId(const std::string& name) {
    uint64_t h = 14695981039346656037ULL;
    for (unsigned char c : name) { h ^= c; h *= 1099511628211ULL; }
    return h;
}

// A thrown class also records the type ids of its ancestors (nearest first, zero padded), so a catch clause for a
// base class matches. Deeper hierarchies than this are cut off.
constexpr unsigned kErrorChainDepth = 8;

std::vector<uint64_t> errorAncestorIds(const std::string& name) {
    std::vector<uint64_t> ids;
    auto& bases = classBaseNames();
    std::string cur = name;
    for (unsigned i = 0; i < kErrorChainDepth; ++i) {
        auto it = bases.find(cur);
        if (it == bases.end() || it->second.empty()) break;
        ids.push_back(errorTypeId(it->second));
        cur = it->second;
    }
    return ids;
}

// True when some class derives (directly) from `name`: only then can a thrown value reach a clause for it by ancestry.
bool isBaseOfAnyClass(const std::string& name) {
    for (const auto& kv : classBaseNames()) if (kv.second == name) return true;
    return false;
}

struct TryTargetGuard {
    std::vector<IRGenerator::TryTarget>& stack;
    bool active = true;
    explicit TryTargetGuard(std::vector<IRGenerator::TryTarget>& s) : stack(s) {}
    void pop() { if (active) { stack.pop_back(); active = false; } }
    ~TryTargetGuard() { pop(); }
};

// The type name shown to the user: errorTypeName() spells `char*` as "* Char".
std::string displayTypeName(const std::string& name) {
    if (name == "* Char") return "char*";
    if (name.rfind("* ", 0) == 0) return displayTypeName(name.substr(2)) + "*";
    return name;
}

} // namespace

llvm::Function* IRGenerator::uncaughtReporter() {
    llvm::Module* mod = currentModule ? &*currentModule : &*Module;
    if (auto* existing = mod->getFunction("__omogi_report_uncaught")) return existing;

    llvm::LLVMContext& ctx = mod->getContext();
    llvm::IRBuilder<> b(ctx);   // separate builder: the generator's insertion state stays untouched
    llvm::Type* i8 = b.getInt8Ty();
    llvm::Type* i32 = b.getInt32Ty();
    llvm::Type* ptr = llvm::PointerType::getUnqual(ctx);

    llvm::Function* fn = llvm::Function::Create(llvm::FunctionType::get(b.getVoidTy(), false),
                                                llvm::Function::InternalLinkage, "__omogi_report_uncaught", mod);
    llvm::FunctionCallee writeFn = mod->getOrInsertFunction(
        !configs.isBareMetal() && configs.resolveTargetOS() == TargetOS::Windows ? "_write" : "write",
        llvm::FunctionType::get(i32, {i32, ptr, i32}, false));

    llvm::GlobalVariable* nameCell = errorGlobal("__omogi_err_name", ptr);
    llvm::GlobalVariable* typeCell = errorGlobal("__omogi_err_type", b.getInt64Ty());
    llvm::GlobalVariable* buf = errorGlobal("__omogi_err_buf", llvm::ArrayType::get(i8, kErrorBufferSize));

    b.SetInsertPoint(llvm::BasicBlock::Create(ctx, "entry", fn));
    auto writeBytes = [&](llvm::Value* data, llvm::Value* length) {
        b.CreateCall(writeFn, {b.getInt32(2), data, length});
    };
    auto writeText = [&](const std::string& text) {
        writeBytes(b.CreateGlobalString(text, "uncaught.text", 0, mod),
                   b.getInt32(static_cast<uint32_t>(text.size())));
    };
    // Writes a NUL-terminated string. Its length is counted here so no particular strlen signature is assumed.
    auto writeCString = [&](llvm::Value* text) {
        llvm::BasicBlock* before = b.GetInsertBlock();
        llvm::BasicBlock* loop = llvm::BasicBlock::Create(ctx, "len.loop", fn);
        llvm::BasicBlock* done = llvm::BasicBlock::Create(ctx, "len.done", fn);
        b.CreateBr(loop);
        b.SetInsertPoint(loop);
        llvm::PHINode* n = b.CreatePHI(i32, 2);
        n->addIncoming(b.getInt32(0), before);
        llvm::Value* c = b.CreateLoad(i8, b.CreateGEP(i8, text, n));
        n->addIncoming(b.CreateAdd(n, b.getInt32(1)), loop);
        b.CreateCondBr(b.CreateICmpEQ(c, b.getInt8(0)), done, loop);
        b.SetInsertPoint(done);
        writeBytes(text, n);
    };

    writeText("error: uncaught exception of type ");
    llvm::Value* typeName = b.CreateLoad(ptr, nameCell);
    // Never read through a null name, should the flag ever be set without a throw.
    writeCString(b.CreateSelect(b.CreateIsNull(typeName),
                                b.CreateGlobalString("unknown", "uncaught.unknown", 0, mod), typeName));

    // A thrown string also shows its text.
    llvm::BasicBlock* isText = llvm::BasicBlock::Create(ctx, "text", fn);
    llvm::BasicBlock* hasText = llvm::BasicBlock::Create(ctx, "text.print", fn);
    llvm::BasicBlock* end = llvm::BasicBlock::Create(ctx, "end", fn);
    b.CreateCondBr(b.CreateICmpEQ(b.CreateLoad(b.getInt64Ty(), typeCell), b.getInt64(errorTypeId("* Char"))),
                   isText, end);
    b.SetInsertPoint(isText);
    llvm::Value* message = b.CreateAlignedLoad(ptr, buf, llvm::MaybeAlign(8));
    b.CreateCondBr(b.CreateIsNull(message), end, hasText);
    b.SetInsertPoint(hasText);
    writeText(": ");
    writeCString(message);
    b.CreateBr(end);

    b.SetInsertPoint(end);
    writeText("\n");
    b.CreateRetVoid();
    return fn;
}

void IRGenerator::emitTryDepth(int delta) {
    llvm::GlobalVariable* depth = errorGlobal("__omogi_try_depth", Builder->getInt32Ty());
    Builder->CreateStore(Builder->CreateAdd(Builder->CreateLoad(Builder->getInt32Ty(), depth),
                                            Builder->getInt32(static_cast<uint32_t>(delta))), depth);
}

void IRGenerator::emitTryExit(size_t fromTarget) {
    if (!Builder->GetInsertBlock() || currentBlockHasTerminator()) return;
    llvm::Function* function = Builder->GetInsertBlock()->getParent();
    int left = 0;
    for (size_t i = fromTarget; i < tryTargets_.size(); ++i)
        if (tryTargets_[i].function == function) ++left;
    if (left) emitTryDepth(-left);
}

// At a failed runtime check: inside a `try` raise `message` as a `char*` error; otherwise fall through with the
// insert point in a block where the caller emits its "print and exit" code.
void IRGenerator::emitCatchableFailure(const std::string& message) {
    if (suppressErrorChecks_) return;   // running cleanups for another error: stop the program
    llvm::Function* function = Builder->GetInsertBlock()->getParent();
    llvm::LLVMContext& ctx = Builder->getContext();
    llvm::Type* ptrTy = llvm::PointerType::getUnqual(ctx);

    llvm::Value* depth = Builder->CreateLoad(Builder->getInt32Ty(),
                                             errorGlobal("__omogi_try_depth", Builder->getInt32Ty()));
    llvm::BasicBlock* raise = llvm::BasicBlock::Create(ctx, "check.throw", function);
    llvm::BasicBlock* stop = llvm::BasicBlock::Create(ctx, "check.stop", function);
    Builder->CreateCondBr(Builder->CreateICmpSGT(depth, Builder->getInt32(0)), raise, stop);

    Builder->SetInsertPoint(raise);
    llvm::ArrayType* chainTy = llvm::ArrayType::get(Builder->getInt64Ty(), kErrorChainDepth);
    Builder->CreateAlignedStore(Builder->CreateGlobalString(message, "check.error"),
                                errorGlobal("__omogi_err_buf",
                                            llvm::ArrayType::get(Builder->getInt8Ty(), kErrorBufferSize)),
                                llvm::MaybeAlign(8));
    Builder->CreateStore(Builder->getInt64(errorTypeId("* Char")),
                         errorGlobal("__omogi_err_type", Builder->getInt64Ty()));
    Builder->CreateStore(Builder->CreateGlobalString("char*", "err.name"), errorGlobal("__omogi_err_name", ptrTy));
    Builder->CreateStore(llvm::Constant::getNullValue(chainTy), errorGlobal("__omogi_err_chain", chainTy));
    emitErrorExit();

    Builder->SetInsertPoint(stop);
}

bool IRGenerator::errorStateIsThreadLocal() const {
    if (configs.isJITMode()) return false;                    // Hybrid counts as JIT: the same module may be JIT-run
    if (configs.uefi) return false;                           // freestanding: no TLS runtime
    if (configs.targetOS == TargetOS::WebAssembly) return false;
    return true;
}

// The module-level cells: __omogi_err_flag (i8), __omogi_err_type (i64 type id), __omogi_err_buf ([256 x i8]) and
// __omogi_err_chain ([8 x i64] ancestor ids).
// linkonce_odr + comdat so every module can define them and the linker keeps one copy.
llvm::GlobalVariable* IRGenerator::errorGlobal(const char* name, llvm::Type* type) {
    llvm::Module* mod = currentModule ? &*currentModule : &*Module;
    if (auto* existing = mod->getGlobalVariable(name)) return existing;
    auto* g = new llvm::GlobalVariable(*mod, type, /*isConstant=*/false, llvm::GlobalValue::LinkOnceODRLinkage,
                                       llvm::Constant::getNullValue(type), name);
    g->setComdat(mod->getOrInsertComdat(name));
    if (type->isArrayTy()) g->setAlignment(llvm::Align(16));
    // Each thread needs its own error state, otherwise two threads throwing at once overwrite each other's flag
    // and payload. Thread-local storage is only emitted where it is known to work: native AOT builds. The ORC
    // JIT (no TLS platform set up in LLJITBuilder), freestanding UEFI (no TLS runtime) and wasm (no atomics/TLS
    // by default) keep plain globals, so `try` stays single-threaded there.
    if (errorStateIsThreadLocal()) {
        g->setThreadLocal(true);
        // ARM64 Bionic refuses to start an executable whose TLS segment is aligned to less than 64 bytes.
        if (configs.targetOS == TargetOS::Android) g->setAlignment(llvm::Align(64));
    }
    return g;
}

// The error flag is set (or, for a throw, about to be set after cleanups). Run the cleanups of every scope between
// here and the handler, then jump to the innermost try of this function, or return from the function leaving the
// flag set for the caller's check. The flag is cleared while cleanups run so a destructor or defer that calls
// functions does not mistake the in-flight error for its own.
void IRGenerator::emitErrorExit(llvm::Value* skip, bool reraise) {
    if (!Builder->GetInsertBlock() || currentBlockHasTerminator()) return;
    llvm::Function* function = Builder->GetInsertBlock()->getParent();
    llvm::GlobalVariable* flag = errorGlobal("__omogi_err_flag", Builder->getInt8Ty());

    const bool toHandler = !tryTargets_.empty() && tryTargets_.back().function == function;
    const size_t depth = toHandler ? tryTargets_.back().dtorDepth : dtorBase_;

    Builder->CreateStore(Builder->getInt8(0), flag);
    {
        const bool savedSuppress = suppressErrorChecks_;
        suppressErrorChecks_ = true;
        emitDtors(depth, skip);
        suppressErrorChecks_ = savedSuppress;
    }
    if (currentBlockHasTerminator()) return;
    llvm::StoreInst* raise = Builder->CreateStore(Builder->getInt8(1), flag);
    if (reraise) raise->setMetadata("omogi.reraise", llvm::MDNode::get(Builder->getContext(), {}));

    if (toHandler) {
        Builder->CreateBr(tryTargets_.back().dispatch);
        return;
    }

    if (activeScope->get("va_list")) {   // same as createReturn
        llvm::Function* vaEnd = llvm::Intrinsic::getOrInsertDeclaration(Module.get(), llvm::Intrinsic::vaend);
        Builder->CreateCall(vaEnd, { activeScope->get("va_list") });
    }
    llvm::Type* retTy = function->getReturnType();
    if (retTy->isVoidTy()) Builder->CreateRetVoid();
    else Builder->CreateRet(llvm::Constant::getNullValue(retTy));   // value is meaningless: the caller checks the flag
}

// After a call: if the callee threw, propagate (cleanups, then the enclosing handler or return).
void IRGenerator::emitErrorCheckAfterCall(llvm::CallInst* call) {
    if (!call || suppressErrorChecks_ || !Builder->GetInsertBlock() || currentBlockHasTerminator()) return;
    if (auto* callee = call->getCalledFunction(); callee && callee->isIntrinsic()) return;

    llvm::Function* function = Builder->GetInsertBlock()->getParent();
    llvm::LLVMContext& ctx = Builder->getContext();
    llvm::GlobalVariable* flag = errorGlobal("__omogi_err_flag", Builder->getInt8Ty());

    llvm::Value* raised = Builder->CreateICmpNE(Builder->CreateLoad(Builder->getInt8Ty(), flag, "err.flag"),
                                                Builder->getInt8(0), "err.raised");
    llvm::BasicBlock* propagate = llvm::BasicBlock::Create(ctx, "err.propagate", function);
    llvm::BasicBlock* cont = llvm::BasicBlock::Create(ctx, "err.cont");
    llvm::Instruction* check = Builder->CreateCondBr(raised, propagate, cont);
    llvm::MDNode* mark = llvm::MDNode::get(ctx, {});   // read by ElideErrorChecks.h
    call->setMetadata("omogi.checked", mark);
    check->setMetadata("omogi.errcheck", mark);

    Builder->SetInsertPoint(propagate);
    emitErrorExit(nullptr, /*reraise=*/true);
    cont->insertInto(function);
    Builder->SetInsertPoint(cont);
}

llvm::Value* IRGenerator::createThrow(const std::shared_ptr<ThrowExpression>& throwExpr, SymbolTableType scope) {
    if (!Builder->GetInsertBlock() || currentBlockHasTerminator()) return nullptr;
    llvm::Function* function = Builder->GetInsertBlock()->getParent();

    if (!throwExpr->value) {   // `throw;`
        if (caughtErrors_.empty() || caughtErrors_.back().function != function) {
            console.reportError(Console::SEMANTIC_ERROR, "'throw;' without a value is only allowed inside a catch block",
                                "To resolve this:\n1. Throw a value: throw <expression>;", throwExpr->getSpan());
            return nullptr;
        }
        const CaughtError& caught = caughtErrors_.back();
        llvm::ArrayType* bufTy = llvm::ArrayType::get(Builder->getInt8Ty(), kErrorBufferSize);
        llvm::ArrayType* chainTy = llvm::ArrayType::get(Builder->getInt64Ty(), kErrorChainDepth);
        llvm::Type* ptrTy = llvm::PointerType::getUnqual(Builder->getContext());
        Builder->CreateMemCpy(errorGlobal("__omogi_err_buf", bufTy), llvm::MaybeAlign(16),
                              caught.buf, llvm::MaybeAlign(16), kErrorBufferSize);
        Builder->CreateStore(Builder->CreateLoad(Builder->getInt64Ty(), caught.type),
                             errorGlobal("__omogi_err_type", Builder->getInt64Ty()));
        Builder->CreateStore(Builder->CreateLoad(ptrTy, caught.name), errorGlobal("__omogi_err_name", ptrTy));
        Builder->CreateStore(Builder->CreateLoad(chainTy, caught.chain), errorGlobal("__omogi_err_chain", chainTy));

        emitErrorExit(caught.var);
        Builder->SetInsertPoint(llvm::BasicBlock::Create(Builder->getContext(), "throw.dead", function));
        return nullptr;
    }

    llvm::Value* val = codegen(throwExpr->value, scope);
    if (!val) {
        console.reportError(Console::RUNTIME_ERROR, "Failed to generate the value of throw", throwExpr->getSpan());
        return nullptr;
    }

    llvm::Type* ty = resolveLLVMType(throwExpr->value->getType());
    llvm::Module* mod = currentModule ? &*currentModule : &*Module;
    const uint64_t size = ty ? mod->getDataLayout().getTypeAllocSize(ty).getFixedValue() : 0;
    if (!ty || size == 0) {
        console.reportError(Console::TYPE_ERROR, "Cannot throw a value of type '" + throwExpr->typeName + "'",
                            "To resolve this:\n1. Throw a value with a size, such as a number, string or struct",
                            throwExpr->getSpan());
        return nullptr;
    }
    if (size > kErrorBufferSize) {
        console.reportError(Console::TYPE_ERROR,
                            "Cannot throw '" + throwExpr->typeName + "': it is " + std::to_string(size) +
                            " bytes and the inline error buffer holds " + std::to_string(kErrorBufferSize),
                            "To resolve this:\n1. Throw a smaller value\n2. Throw a pointer to the data instead",
                            throwExpr->getSpan());
        return nullptr;
    }

    llvm::GlobalVariable* buf = errorGlobal("__omogi_err_buf", llvm::ArrayType::get(Builder->getInt8Ty(), kErrorBufferSize));
    llvm::GlobalVariable* typeId = errorGlobal("__omogi_err_type", Builder->getInt64Ty());

    // Aggregates evaluate to their address (see ReturnExpression codegen): copy the bytes. Scalars are stored.
    if (val->getType()->isPointerTy() && (ty->isStructTy() || ty->isArrayTy())) {
        Builder->CreateMemCpy(buf, llvm::MaybeAlign(16), val, llvm::MaybeAlign(1), size);
    } else {
        if (val->getType() != ty) {
            llvm::Value* casted = generateCast(val, ty);
            if (!casted) {
                console.reportError(Console::TYPE_ERROR, "Cannot convert the thrown value to '" + throwExpr->typeName + "'",
                                    throwExpr->getSpan());
                return nullptr;
            }
            val = casted;
        }
        Builder->CreateStore(val, buf);
    }
    Builder->CreateStore(Builder->getInt64(errorTypeId(throwExpr->typeName)), typeId);
    Builder->CreateStore(Builder->CreateGlobalString(displayTypeName(throwExpr->typeName), "err.name"),
                         errorGlobal("__omogi_err_name", llvm::PointerType::getUnqual(Builder->getContext())));
    {
        // Always rewritten, so the chain of an earlier throw can never match this one.
        llvm::ArrayType* chainTy = llvm::ArrayType::get(Builder->getInt64Ty(), kErrorChainDepth);
        llvm::GlobalVariable* chain = errorGlobal("__omogi_err_chain", chainTy);
        const std::vector<uint64_t> ids = errorAncestorIds(throwExpr->typeName);
        std::vector<llvm::Constant*> elems;
        for (unsigned i = 0; i < kErrorChainDepth; ++i)
            elems.push_back(Builder->getInt64(i < ids.size() ? ids[i] : 0));
        Builder->CreateStore(llvm::ConstantArray::get(chainTy, elems), chain);
    }

    // A thrown local is moved into the buffer: its destructor must not run on the way out (same rule as return).
    llvm::Value* moved = nullptr;
    if (auto* ld = llvm::dyn_cast_or_null<llvm::LoadInst>(val)) moved = ld->getPointerOperand()->stripPointerCasts();
    else if (llvm::isa_and_nonnull<llvm::AllocaInst>(val)) moved = val;

    emitErrorExit(moved);

    // Anything emitted after the throw needs a valid insertion point; this block has no predecessors.
    llvm::BasicBlock* dead = llvm::BasicBlock::Create(Builder->getContext(), "throw.dead", function);
    Builder->SetInsertPoint(dead);
    return nullptr;
}

llvm::Value* IRGenerator::createTry(const std::shared_ptr<TryExpression>& tryExpr, SymbolTableType scope) {
    if (!Builder->GetInsertBlock() || currentBlockHasTerminator()) return nullptr;
    llvm::Function* function = Builder->GetInsertBlock()->getParent();
    llvm::LLVMContext& ctx = Builder->getContext();

    llvm::BasicBlock* dispatch = llvm::BasicBlock::Create(ctx, "try.dispatch", function);
    // Detached until the end, like createIfStatement's merge block, so it is the last block of the try in layout.
    llvm::BasicBlock* end = llvm::BasicBlock::Create(ctx, "try.end");

    llvm::GlobalVariable* flag = errorGlobal("__omogi_err_flag", Builder->getInt8Ty());
    llvm::GlobalVariable* typeId = errorGlobal("__omogi_err_type", Builder->getInt64Ty());
    llvm::GlobalVariable* buf = errorGlobal("__omogi_err_buf", llvm::ArrayType::get(Builder->getInt8Ty(), kErrorBufferSize));
    llvm::ArrayType* chainTy = llvm::ArrayType::get(Builder->getInt64Ty(), kErrorChainDepth);
    llvm::GlobalVariable* chain = errorGlobal("__omogi_err_chain", chainTy);
    llvm::Module* mod = currentModule ? &*currentModule : &*Module;

    // ---- the try body: a throw inside it (or in a callee, via the call check) lands in `dispatch` ----
    {
        TryTargetGuard guard(tryTargets_);
        tryTargets_.push_back({function, dispatch, dtorScopes_.size()});

        pushScope();
        struct ScopeGuard { IRGenerator* gen; ~ScopeGuard() { gen->popScope(); } } scopeGuard{this};
        beginDtorScope();
        emitTryDepth(1);
        codegen(tryExpr->body, scope);
        endDtorScope();
        if (!currentBlockHasTerminator()) emitTryDepth(-1);
        guard.pop();   // clauses run outside this try: a throw in a catch block goes to the next one out
    }
    if (!currentBlockHasTerminator()) Builder->CreateBr(end);

    // ---- dispatch: first clause whose type matches wins; no match propagates outward ----
    Builder->SetInsertPoint(dispatch);
    emitTryDepth(-1);
    llvm::Value* thrownType = Builder->CreateLoad(Builder->getInt64Ty(), typeId, "err.type");

    bool sawCatchAll = false;
    for (const auto& clause : tryExpr->clauses) {
        const bool typed = !clause.isCatchAll;
        llvm::BasicBlock* next = nullptr;

        if (typed) {
            llvm::BasicBlock* match = llvm::BasicBlock::Create(ctx, "catch.match", function);
            next = llvm::BasicBlock::Create(ctx, "catch.next", function);
            llvm::Value* wanted = Builder->getInt64(errorTypeId(clause.typeName));
            llvm::Value* hit = Builder->CreateICmpEQ(thrownType, wanted, "catch.hit");
            if (isBaseOfAnyClass(clause.typeName)) {   // `catch (e: Base)` also takes a thrown Derived
                for (unsigned i = 0; i < kErrorChainDepth; ++i) {
                    llvm::Value* slot = Builder->CreateConstInBoundsGEP2_32(chainTy, chain, 0, i);
                    llvm::Value* anc = Builder->CreateLoad(Builder->getInt64Ty(), slot, "err.anc");
                    hit = Builder->CreateOr(hit, Builder->CreateICmpEQ(anc, wanted), "catch.hit.anc");
                }
            }
            Builder->CreateCondBr(hit, match, next);
            Builder->SetInsertPoint(match);
        }

        Builder->CreateStore(Builder->getInt8(0), flag);   // handled: the error is no longer in flight

        pushScope();
        struct ScopeGuard { IRGenerator* gen; ~ScopeGuard() { gen->popScope(); } } scopeGuard{this};
        beginDtorScope();
        llvm::Value* catchVar = nullptr;

        // Save the error before anything in the clause can throw over it (for `throw;`).
        llvm::IRBuilder<> entryBuilder(&function->getEntryBlock(), function->getEntryBlock().begin());
        llvm::ArrayType* bufTy = llvm::ArrayType::get(Builder->getInt8Ty(), kErrorBufferSize);
        llvm::Type* ptrTy = llvm::PointerType::getUnqual(ctx);
        CaughtError caught{function,
                           entryBuilder.CreateAlloca(bufTy, nullptr, "caught.buf"),
                           entryBuilder.CreateAlloca(Builder->getInt64Ty(), nullptr, "caught.type"),
                           entryBuilder.CreateAlloca(ptrTy, nullptr, "caught.name"),
                           entryBuilder.CreateAlloca(chainTy, nullptr, "caught.chain"),
                           nullptr};
        caught.buf->setAlignment(llvm::Align(16));
        Builder->CreateMemCpy(caught.buf, llvm::MaybeAlign(16), buf, llvm::MaybeAlign(16), kErrorBufferSize);
        Builder->CreateStore(Builder->CreateLoad(Builder->getInt64Ty(), typeId), caught.type);
        Builder->CreateStore(Builder->CreateLoad(ptrTy, errorGlobal("__omogi_err_name", ptrTy)), caught.name);
        Builder->CreateStore(Builder->CreateLoad(chainTy, chain), caught.chain);

        if (clause.decl) {
            llvm::Value* declValue = codegen(clause.decl, scope);   // `let e: T;`
            llvm::Value* var = declValue ? declValue->stripPointerCasts() : nullptr;
            if (!llvm::isa_and_nonnull<llvm::AllocaInst>(var) && !llvm::isa_and_nonnull<llvm::GlobalVariable>(var))
                var = activeScope->get(clause.varName);   // the declaration did not hand back its storage
            llvm::Type* varTy = resolveLLVMType(clause.decl->type);
            if (!var || !varTy) {
                console.reportError(Console::INTERNAL_ERROR,
                                    "Could not find the storage of catch variable '" + clause.varName + "'",
                                    clause.decl->getSpan());
                endDtorScope();
                return nullptr;
            }
            const uint64_t size = mod->getDataLayout().getTypeAllocSize(varTy).getFixedValue();
            if (size > kErrorBufferSize) {
                console.reportError(Console::TYPE_ERROR,
                                    "Catch variable '" + clause.varName + "' has type '" + clause.typeName + "' which is " +
                                    std::to_string(size) + " bytes; the inline error buffer holds " +
                                    std::to_string(kErrorBufferSize),
                                    clause.decl->getSpan());
                endDtorScope();
                return nullptr;
            }
            if (clause.bindsAny) {   // the text of a thrown string, otherwise the name of the thrown type
                llvm::Value* isText = Builder->CreateICmpEQ(thrownType, Builder->getInt64(errorTypeId("* Char")));
                llvm::Value* text = Builder->CreateAlignedLoad(ptrTy, buf, llvm::MaybeAlign(8));
                llvm::Value* typeName = Builder->CreateLoad(ptrTy, errorGlobal("__omogi_err_name", ptrTy));
                Builder->CreateStore(Builder->CreateSelect(isText, text, typeName), var);
            } else {
                Builder->CreateMemCpy(var, llvm::MaybeAlign(1), buf, llvm::MaybeAlign(16), size);
            }
            catchVar = var;
        }

        caught.var = catchVar;
        caughtErrors_.push_back(caught);
        codegen(clause.body, scope);
        caughtErrors_.pop_back();
        endDtorScope();
        if (!currentBlockHasTerminator()) Builder->CreateBr(end);

        if (typed) {
            Builder->SetInsertPoint(next);
        } else {
            sawCatchAll = true;
            break;   // the front end rejects clauses after a catch-all
        }
    }

    if (!sawCatchAll) {
        // Nothing matched: the error is still in flight. `tryTargets_` no longer holds this try, so this goes to
        // the enclosing try in this function, or returns with the flag set for the caller.
        emitErrorExit(nullptr, /*reraise=*/true);
    }

    end->insertInto(function);
    Builder->SetInsertPoint(end);
    return nullptr;
}

} // namespace Omogiscript