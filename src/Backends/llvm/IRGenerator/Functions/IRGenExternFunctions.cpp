#include <omogiscript/extern/MissingExterns.h>
#include <omogiscript/Backends/LLVM/CCall.h>
#include <sys/stat.h>
#include "IRGenFunctionsInternal.h"

namespace Omogiscript {

// BEGIN C ABI
// LLVM does not apply a C ABI to struct values: the front end has to. Without this, C functions that
// take or return structs read the wrong registers. x86_64 only (System V and Windows).
namespace {

struct CAbiSlot {
    llvm::Type* original = nullptr;
    std::vector<llvm::Type*> pieces;   // register-sized values the struct travels in
    bool indirect = false;             // passed or returned through memory
};

// System V: collect the scalar members of `type`. False when the layout is one we do not handle.
bool cabiLeaves(llvm::Type* type, uint64_t offset, const llvm::DataLayout& dl,
                std::vector<std::pair<uint64_t, llvm::Type*>>& out) {
    if (auto* st = llvm::dyn_cast<llvm::StructType>(type)) {
        const llvm::StructLayout* layout = dl.getStructLayout(st);
        for (unsigned i = 0; i < st->getNumElements(); ++i)
            if (!cabiLeaves(st->getElementType(i), offset + layout->getElementOffset(i).getFixedValue(), dl, out))
                return false;
        return true;
    }
    if (auto* at = llvm::dyn_cast<llvm::ArrayType>(type)) {
        const uint64_t step = dl.getTypeAllocSize(at->getElementType()).getFixedValue();
        for (uint64_t i = 0; i < at->getNumElements(); ++i)
            if (!cabiLeaves(at->getElementType(), offset + i * step, dl, out)) return false;
        return true;
    }
    if (!type->isIntegerTy() && !type->isPointerTy() && !type->isFloatTy() && !type->isDoubleTy()) return false;
    out.emplace_back(offset, type);
    return true;
}

// The architectures whose struct passing is implemented.
bool cabiArch(const llvm::Triple& triple) {
    return triple.getArch() == llvm::Triple::x86_64 || triple.getArch() == llvm::Triple::riscv32;
}

bool cabiClassify(llvm::StructType* st, bool windows, const llvm::DataLayout& dl, CAbiSlot& slot, bool riscv = false) {
    llvm::LLVMContext& ctx = st->getContext();
    const uint64_t size = dl.getTypeAllocSize(st).getFixedValue();
    if (size == 0) return false;

    if (riscv) {   // ilp32: up to two 32-bit registers, anything larger by address
        llvm::Type* word = llvm::Type::getInt32Ty(ctx);
        if (size > 8) slot.indirect = true;
        else if (size <= 4) slot.pieces.push_back(word);
        else if (dl.getABITypeAlign(st).value() == 8) slot.pieces.push_back(llvm::Type::getInt64Ty(ctx));
        else slot.pieces.push_back(llvm::ArrayType::get(word, 2));
        return true;
    }

    if (windows) {   // 1, 2, 4 and 8 bytes travel as an integer, everything else by address
        if (size == 1 || size == 2 || size == 4 || size == 8)
            slot.pieces.push_back(llvm::IntegerType::get(ctx, static_cast<unsigned>(size * 8)));
        else
            slot.indirect = true;
        return true;
    }

    if (size > 16) { slot.indirect = true; return true; }
    std::vector<std::pair<uint64_t, llvm::Type*>> leaves;
    if (!cabiLeaves(st, 0, dl, leaves)) return false;
    for (const auto& [offset, type] : leaves)
        if (offset % dl.getABITypeAlign(type).value() != 0) { slot.indirect = true; return true; }

    for (uint64_t start = 0; start < size; start += 8) {
        bool integer = false, high = false, isDouble = false, any = false;
        for (const auto& [offset, type] : leaves) {
            if (offset < start || offset >= start + 8) continue;
            any = true;
            if (type->isIntegerTy() || type->isPointerTy()) integer = true;
            if (type->isDoubleTy()) isDouble = true;
            if (offset >= start + 4) high = true;
        }
        const unsigned bytes = static_cast<unsigned>(std::min<uint64_t>(8, size - start));
        if (integer || !any)  slot.pieces.push_back(llvm::IntegerType::get(ctx, bytes * 8));
        else if (isDouble)    slot.pieces.push_back(llvm::Type::getDoubleTy(ctx));
        else if (high)        slot.pieces.push_back(llvm::FixedVectorType::get(llvm::Type::getFloatTy(ctx), 2));
        else                  slot.pieces.push_back(llvm::Type::getFloatTy(ctx));
    }
    return true;
}

// Stack space that holds both the struct and the registers it is moved through.
llvm::AllocaInst* cabiTemp(llvm::IRBuilder<>& b, const CAbiSlot& slot, const llvm::DataLayout& dl) {
    const uint64_t size = dl.getTypeAllocSize(slot.original).getFixedValue();
    auto* bytes = llvm::ArrayType::get(b.getInt8Ty(), std::max<uint64_t>((size + 7) / 8 * 8, 16));
    llvm::AllocaInst* temp = b.CreateAlloca(size > 16 ? slot.original : static_cast<llvm::Type*>(bytes));
    temp->setAlignment(llvm::Align(16));
    return temp;
}

// Replaces the declaration `raw` with one that follows the C ABI, and returns an internal function with
// the original signature that converts between the two. Returns `raw` when nothing needs converting.
llvm::Function* cabiWrap(llvm::Function* raw, bool windows, bool indirectCall = false) {
    llvm::FunctionType* rawType = raw->getFunctionType();
    llvm::Module& module = *raw->getParent();
    const llvm::DataLayout& dl = module.getDataLayout();
    llvm::LLVMContext& ctx = module.getContext();

    bool hasStruct = rawType->getReturnType()->isStructTy();
    for (llvm::Type* t : rawType->params()) hasStruct = hasStruct || t->isStructTy();
    if (!hasStruct || rawType->isVarArg() || !raw->isDeclaration() || !raw->use_empty()) return raw;

    llvm::Type* pointer = llvm::PointerType::get(ctx, 0);
    const bool riscv = module.getTargetTriple().getArch() == llvm::Triple::riscv32;
    llvm::Type* loweredReturn = rawType->getReturnType();
    CAbiSlot result;
    int gprs = 6, sses = 8;   // System V argument registers
    std::vector<llvm::Type*> loweredParams;
    if (auto* st = llvm::dyn_cast<llvm::StructType>(loweredReturn)) {
        result.original = st;
        if (!cabiClassify(st, windows, dl, result, riscv)) return raw;
        if (result.indirect) {
            loweredReturn = llvm::Type::getVoidTy(ctx);
            loweredParams.push_back(pointer);
            --gprs;
        } else if (result.pieces.size() == 1) {
            loweredReturn = result.pieces[0];
        } else {
            loweredReturn = llvm::StructType::get(ctx, result.pieces);
        }
    }

    std::vector<CAbiSlot> slots(rawType->getNumParams());
    std::vector<std::pair<unsigned, llvm::Type*>> byVals;
    for (unsigned i = 0; i < rawType->getNumParams(); ++i) {
        llvm::Type* t = rawType->getParamType(i);
        CAbiSlot& slot = slots[i];
        auto* st = llvm::dyn_cast<llvm::StructType>(t);
        if (!st) {
            loweredParams.push_back(t);
            // A scalar that no longer fits goes on the stack and uses up no register.
            const int need = t->isIntegerTy(128) ? 2 : 1;
            if (t->isFloatingPointTy() || t->isVectorTy()) sses = std::max(sses - 1, 0);
            else if (gprs >= need) gprs -= need;
            continue;
        }
        slot.original = st;
        if (!cabiClassify(st, windows, dl, slot, riscv)) return raw;
        if (!windows && !riscv && !slot.indirect) {
            int needGpr = 0, needSse = 0;
            for (llvm::Type* piece : slot.pieces) (piece->isIntegerTy() ? needGpr : needSse)++;
            // A struct is never split between registers and the stack.
            if (needGpr > gprs || needSse > sses) slot.indirect = true;
            else { gprs -= needGpr; sses -= needSse; }
        }
        if (slot.indirect) {
            if (riscv) {}   // a plain pointer to a copy
            else if (!windows) byVals.emplace_back(static_cast<unsigned>(loweredParams.size()), st);
            else --gprs;
            loweredParams.push_back(pointer);
        } else {
            loweredParams.insert(loweredParams.end(), slot.pieces.begin(), slot.pieces.end());
        }
    }

    const std::string name = raw->getName().str();
    raw->setName("");
    llvm::Function* target = llvm::Function::Create(
        llvm::FunctionType::get(loweredReturn, loweredParams, false), llvm::Function::ExternalLinkage, name, &module);
    target->setCallingConv(raw->getCallingConv());
    target->setDLLStorageClass(raw->getDLLStorageClass());
    raw->eraseFromParent();

    std::vector<llvm::Type*> wrapperParams(rawType->param_begin(), rawType->param_end());
    if (indirectCall) wrapperParams.insert(wrapperParams.begin(), pointer);
    llvm::Function* wrapper = llvm::Function::Create(
        llvm::FunctionType::get(rawType->getReturnType(), wrapperParams, false),
        llvm::Function::InternalLinkage, "__cabi." + name, &module);
    llvm::IRBuilder<> b(llvm::BasicBlock::Create(ctx, "entry", wrapper));
    std::vector<llvm::Value*> args;
    llvm::AllocaInst* resultTemp = nullptr;
    if (result.original) {
        resultTemp = cabiTemp(b, result, dl);
        if (result.indirect) args.push_back(resultTemp);
    }
    for (unsigned i = 0; i < rawType->getNumParams(); ++i) {
        llvm::Value* value = wrapper->getArg(i + (indirectCall ? 1 : 0));
        const CAbiSlot& slot = slots[i];
        if (!slot.original) { args.push_back(value); continue; }
        llvm::AllocaInst* temp = cabiTemp(b, slot, dl);
        b.CreateStore(value, temp);
        if (slot.indirect) { args.push_back(temp); continue; }
        for (size_t p = 0; p < slot.pieces.size(); ++p)
            args.push_back(b.CreateAlignedLoad(slot.pieces[p],
                b.CreateConstInBoundsGEP1_64(b.getInt8Ty(), temp, p * 8), llvm::Align(8)));
    }

    llvm::CallInst* call = indirectCall
        ? b.CreateCall(target->getFunctionType(), wrapper->getArg(0), args)
        : b.CreateCall(target, args);
    call->setCallingConv(target->getCallingConv());
    auto addAttr = [&](unsigned index, llvm::Attribute attr) {
        target->addParamAttr(index, attr);   // the declaration records the lowering (see cCallbackThunk)
        call->addParamAttr(index, attr);
    };
    if (result.indirect) addAttr(0, llvm::Attribute::getWithStructRetType(ctx, result.original));
    for (const auto& [index, type] : byVals) {
        addAttr(index, llvm::Attribute::getWithByValType(ctx, type));
        addAttr(index, llvm::Attribute::getWithAlignment(ctx, std::max(llvm::Align(8), dl.getABITypeAlign(type))));
    }

    if (rawType->getReturnType()->isVoidTy()) {
        b.CreateRetVoid();
    } else if (!result.original) {
        b.CreateRet(call);
    } else {
        if (!result.indirect) {
            for (size_t p = 0; p < result.pieces.size(); ++p) {
                llvm::Value* piece = result.pieces.size() == 1 ? static_cast<llvm::Value*>(call)
                    : b.CreateExtractValue(call, {static_cast<unsigned>(p)});
                b.CreateAlignedStore(piece, b.CreateConstInBoundsGEP1_64(b.getInt8Ty(), resultTemp, p * 8), llvm::Align(8));
            }
        }
        b.CreateRet(b.CreateLoad(result.original, resultTemp));
    }
    return wrapper;
}

bool cabiHasStruct(llvm::FunctionType* type) {
    bool found = type->getReturnType()->isStructTy();
    for (llvm::Type* t : type->params()) found = found || t->isStructTy();
    return found;
}

} // namespace

llvm::Type* cMarkerType(llvm::LLVMContext& context) {
    llvm::StructType* marker = llvm::StructType::getTypeByName(context, "omogi.cabi");
    return marker ? marker : llvm::StructType::create(context, {}, "omogi.cabi");
}

bool stripCMarker(llvm::FunctionType*& type) {
    if (!type || type->getNumParams() == 0) return false;
    auto* last = llvm::dyn_cast<llvm::StructType>(type->params().back());
    if (!last || !last->hasName() || last->getName() != "omogi.cabi") return false;
    std::vector<llvm::Type*> params(type->param_begin(), type->param_end() - 1);
    type = llvm::FunctionType::get(type->getReturnType(), params, type->isVarArg());
    return true;
}

static llvm::Value* toCPointer(llvm::IRBuilder<>& b, llvm::Value* pointer);

llvm::CallInst* emitCCall(llvm::IRBuilder<>& b, llvm::FunctionType* type, llvm::Value* pointer,
                          std::vector<llvm::Value*> args) {
    llvm::Module& module = *b.GetInsertBlock()->getModule();
    const llvm::Triple& triple = module.getTargetTriple();
    useCallbackThunks(b, args);
    pointer = toCPointer(b, pointer);
    if (!cabiArch(triple) || !cabiHasStruct(type)) return b.CreateCall(type, pointer, args);
    llvm::Function* raw = llvm::Function::Create(type, llvm::Function::ExternalLinkage, "__cabi.target", &module);
    llvm::Function* wrapper = cabiWrap(raw, triple.isOSWindows(), true);
    if (!wrapper->getName().starts_with("__cabi.")) { wrapper->eraseFromParent(); return b.CreateCall(type, pointer, args); }
    // The declaration only carried the lowered signature; nothing refers to it.
    for (llvm::Function& f : llvm::make_early_inc_range(module))
        if (f.isDeclaration() && f.use_empty() && f.getName().starts_with("__cabi.target")) f.eraseFromParent();
    args.insert(args.begin(), pointer);
    return b.CreateCall(wrapper, args);
}

llvm::Function* cCallbackThunk(llvm::Function* fn) {
    llvm::Module& module = *fn->getParent();
    const llvm::Triple& triple = module.getTargetTriple();
    llvm::FunctionType* type = fn->getFunctionType();
    if (!cabiArch(triple) || !cabiHasStruct(type) || type->isVarArg() ||
        fn->hasFnAttribute("os.cextern") || fn->getName().starts_with("__cabi.")) return fn;
    const std::string name = "__ccallback." + fn->getName().str();
    if (llvm::Function* made = module.getFunction(name)) return made;

    const llvm::DataLayout& dl = module.getDataLayout();
    const bool windows = triple.isOSWindows();
    // Lower a throwaway declaration of the same signature to learn what C passes.
    llvm::Function* probe = llvm::Function::Create(type, llvm::Function::ExternalLinkage, "__cprobe", &module);
    llvm::Function* wrapper = cabiWrap(probe, windows);
    if (!wrapper->getName().starts_with("__cabi.")) { wrapper->eraseFromParent(); return fn; }
    llvm::Function* lowered = module.getFunction("__cprobe");

    llvm::Function* thunk = llvm::Function::Create(lowered->getFunctionType(), llvm::Function::InternalLinkage, name, &module);
    thunk->setAttributes(lowered->getAttributes());
    wrapper->eraseFromParent();
    lowered->eraseFromParent();

    llvm::IRBuilder<> b(llvm::BasicBlock::Create(module.getContext(), "entry", thunk));
    const bool sret = thunk->arg_size() && thunk->hasParamAttribute(0, llvm::Attribute::StructRet);
    unsigned next = sret ? 1 : 0;
    std::vector<llvm::Value*> args;
    for (llvm::Type* t : type->params()) {
        auto* st = llvm::dyn_cast<llvm::StructType>(t);
        if (!st) { args.push_back(thunk->getArg(next++)); continue; }
        CAbiSlot slot;
        slot.original = st;
        cabiClassify(st, windows, dl, slot, triple.getArch() == llvm::Triple::riscv32);
        // In memory when classified so, or when the registers had run out: then C passed one pointer.
        llvm::Argument* first = thunk->getArg(next);
        const bool inMemory = slot.indirect || thunk->hasParamAttribute(next, llvm::Attribute::ByVal);
        if (inMemory) { args.push_back(b.CreateLoad(st, first)); ++next; continue; }
        llvm::AllocaInst* temp = cabiTemp(b, slot, dl);
        for (size_t p = 0; p < slot.pieces.size(); ++p)
            b.CreateAlignedStore(thunk->getArg(next++),
                b.CreateConstInBoundsGEP1_64(b.getInt8Ty(), temp, p * 8), llvm::Align(8));
        args.push_back(b.CreateLoad(st, temp));
    }
    llvm::CallInst* call = b.CreateCall(fn, args);

    llvm::Type* returned = thunk->getReturnType();
    if (sret) {
        b.CreateStore(call, thunk->getArg(0));
        b.CreateRetVoid();
    } else if (returned->isVoidTy()) {
        b.CreateRetVoid();
    } else if (auto* st = llvm::dyn_cast<llvm::StructType>(type->getReturnType())) {
        CAbiSlot slot;
        slot.original = st;
        llvm::AllocaInst* temp = cabiTemp(b, slot, dl);
        b.CreateStore(call, temp);
        b.CreateRet(b.CreateLoad(returned, temp));
    } else {
        b.CreateRet(call);
    }
    return thunk;
}

// A pointer only known at run time may be an OmogiScript function that was stored in an `extern fn` variable,
// field or array. C code (and calls through `extern fn`) need its thunk, so swap it in when the address matches.
// The comparisons live in one shared function (filled in by defineCallbackLookup): written out at every
// call site they made up most of a large program's IR.
static llvm::Value* toCPointer(llvm::IRBuilder<>& b, llvm::Value* pointer) {
    llvm::Module& module = *b.GetInsertBlock()->getModule();
    if (!cabiArch(module.getTargetTriple())) return pointer;
    auto* ptr = llvm::PointerType::getUnqual(module.getContext());
    return b.CreateCall(module.getOrInsertFunction("__c.thunk", llvm::FunctionType::get(ptr, {ptr}, false)), {pointer});
}

void useCallbackThunks(llvm::IRBuilder<>& b, std::vector<llvm::Value*>& args) {
    for (llvm::Value*& arg : args) {
        if (auto* fn = llvm::dyn_cast<llvm::Function>(arg)) arg = cCallbackThunk(fn);
        else if (arg->getType()->isPointerTy() && !llvm::isa<llvm::Constant>(arg) && !llvm::isa<llvm::AllocaInst>(arg))
            arg = toCPointer(b, arg);
    }
}
llvm::Value* fromCPointer(llvm::IRBuilder<>& b, llvm::FunctionType* type, llvm::Value* pointer) {
    llvm::Module& module = *b.GetInsertBlock()->getModule();
    if (!cabiArch(module.getTargetTriple()) || !cabiHasStruct(type) ||
        llvm::isa<llvm::Function>(pointer)) return pointer;
    auto* ptr = llvm::PointerType::getUnqual(module.getContext());
    return b.CreateCall(module.getOrInsertFunction("__c.unthunk", llvm::FunctionType::get(ptr, {ptr}, false)), {pointer});
}

// Runs once every function exists, so the list of possible callbacks is complete.
static void defineThunkLookup(llvm::Module& module) {
    llvm::Function* lookup = module.getFunction("__c.thunk");
    if (!lookup || !lookup->isDeclaration()) return;
    lookup->setLinkage(llvm::Function::InternalLinkage);
    lookup->addFnAttr(llvm::Attribute::NoInline);
    std::vector<llvm::Function*> candidates;
    for (llvm::Function& f : module)
        if (!f.isIntrinsic() && !f.getName().starts_with("__c") && !f.hasFnAttribute("os.cextern") &&
            cabiHasStruct(f.getFunctionType()))
            candidates.push_back(&f);
    llvm::IRBuilder<> b(llvm::BasicBlock::Create(module.getContext(), "entry", lookup));
    llvm::Value* pointer = lookup->getArg(0);
    for (llvm::Function* f : candidates) {
        llvm::Function* thunk = cCallbackThunk(f);
        if (thunk != f) pointer = b.CreateSelect(b.CreateICmpEQ(lookup->getArg(0), f), thunk, pointer);
    }
    b.CreateRet(pointer);
}

void defineCallbackLookup(llvm::Module& module) {
    defineThunkLookup(module); // first: the reverse lookup below lists the thunks it makes
    llvm::Function* lookup = module.getFunction("__c.unthunk");
    if (!lookup || !lookup->isDeclaration()) return;
    lookup->setLinkage(llvm::Function::InternalLinkage);
    lookup->addFnAttr(llvm::Attribute::NoInline);
    llvm::IRBuilder<> b(llvm::BasicBlock::Create(module.getContext(), "entry", lookup));
    llvm::Value* pointer = lookup->getArg(0);
    for (llvm::Function& thunk : module) {
        if (!thunk.getName().starts_with("__ccallback.")) continue;
        if (llvm::Function* original = module.getFunction(thunk.getName().drop_front(12)))
            pointer = b.CreateSelect(b.CreateICmpEQ(lookup->getArg(0), &thunk), original, pointer);
    }
    b.CreateRet(pointer);
}
// END C ABI

llvm::Function* IRGenerator::createExternFunction(
    std::shared_ptr<FunctionExpression> func,
    SymbolTableType scope
) {
    std::string& name = func->mangledName;
    std::string& externName = func->externName;

    // A struct-passing extern is called through its ABI wrapper (see cabiWrap), never directly.
    if (llvm::Function* wrapper = Module->getFunction("__cabi." + externName)) {
        activeScope->set(name, wrapper);
        activeScope->set(externName, wrapper);
        return wrapper;
    }

    // Reuse an existing declaration of this extern. A C symbol has exactly one
    // linker-visible name; creating a second llvm::Function with the same
    // externName gets auto-suffixed to "foo.1", "foo.2" ... which are not real
    // exports and break the AOT link. Types may differ between declarations;
    // the C ABI does not care, so the first one wins.
    if (llvm::Function* existing = Module->getFunction(externName)) {
        activeScope->set(name, existing);
        if (!externName.empty() && externName != name) {
            activeScope->set(externName, existing);
        }
        return existing;
    }
    
    // Resolve platform-specific library paths
    auto targetOS = configs.resolveTargetOS();
    std::string genericStatic;
    std::string genericDynamic;
    
    // Select appropriate library paths based on target OS and compilation mode
    switch (targetOS) {
        case TargetOS::Windows:
            genericStatic = !func->windowsStatic.empty() ? func->windowsStatic : func->genericStatic;
            genericDynamic = !func->windowsDynamic.empty() ? func->windowsDynamic : func->genericDynamic;
            break;
            
        case TargetOS::Linux:
        case TargetOS::FreeBSD:
        case TargetOS::Android:
            genericStatic = !func->linuxStatic.empty() ? func->linuxStatic : func->genericStatic;
            genericDynamic = !func->linuxShared.empty() ? func->linuxShared : func->genericDynamic;
            break;
            
        case TargetOS::MacOS:
        case TargetOS::iOS:
            genericStatic = !func->macosStatic.empty() ? func->macosStatic : func->genericStatic;
            genericDynamic = !func->macosShared.empty() ? func->macosShared : func->genericDynamic;
            break;
            
        case TargetOS::WebAssembly:
            // WebAssembly typically uses static linking or imports
            genericStatic = func->genericStatic;
            genericDynamic = func->genericDynamic;
            break;
            
        default:
            // Fallback to generic paths
            genericStatic = func->genericStatic;
            genericDynamic = func->genericDynamic;
            break;
    }
    
    // Fallback to legacy fields if platform-specific ones are empty
    if (genericStatic.empty() && !func->genericStatic.empty()) {
        genericStatic = func->genericStatic;
    }
    if (genericDynamic.empty() && !func->genericDynamic.empty()) {
        genericDynamic = func->genericDynamic;
    }

        // Treat "C"/"C++" as C/C++ linkage from the process image, not as a library path.
    if (genericDynamic == "C" || genericDynamic == "C++" || genericDynamic == "c" || genericDynamic == "c++") {
        genericDynamic.clear();
        genericStatic.clear();
    }

    // A library that is not found as written (bare name, wrong folder) is looked up under ./dependencies.
    {
        const bool preferMingw = (targetOS == TargetOS::Windows);
        std::string located = findLibraryInDependencies(genericDynamic, preferMingw);
        if (!located.empty()) {
            DEBUG_LOG("[Extern] Located dynamic library '" + genericDynamic + "' at '" + located + "'");
            genericDynamic = located;
        }
        located = findLibraryInDependencies(genericStatic, preferMingw);
        if (!located.empty()) {
            DEBUG_LOG("[Extern] Located static library '" + genericStatic + "' at '" + located + "'");
            genericStatic = located;
        }
    }
    
    // The extern lists libraries, but none for this target (e.g. only "ws2_32.dll" on a Linux build).
    // Without this check the function falls through to the C-library resolver, which can bind a
    // same-named libc symbol (socket, send, ...) to a declaration written for the Windows ABI, or
    // report a "Failed to resolve" error that does not say why.
    // riscv32-none has no libraries to choose from: the linker (or the board SDK) supplies every symbol.
    // WebAssembly is the same: nothing can be probed on the build machine, and wasm-ld reports what is missing.
    // None of the per-OS rules below apply.
    const bool wasm = targetOS == TargetOS::WebAssembly;
    const bool noOS = configs.isBareMetal() || wasm;

    if (!noOS && genericDynamic.empty() && genericStatic.empty()) {
        const std::string* listed = nullptr;
        for (const std::string* p : { &func->windowsDynamic, &func->windowsStatic,
                                      &func->linuxShared,    &func->linuxStatic,
                                      &func->macosShared,    &func->macosStatic }) {
            if (!p->empty()) { listed = p; break; }
        }
        if (listed) {
            console.reportError(Console::LINK_ERROR,
                "Extern function '" + externName + "' lists only '" + *listed +
                "'; no library was given for target " + targetOSDisplayName(targetOS) +
                ". Add a library for this target to the extern, or import the platform module for it.",
                func->getSpan());
            return nullptr;
        }
    }

    llvm::Type* returnType = resolveLLVMType(func->returnType);
    std::vector<std::shared_ptr<Expression>>& params = func->parameters;
    bool isVarArg = func->isVarArg;

    std::vector<llvm::Type*> paramTypes;
    for (const auto& param : params) {
        paramTypes.push_back(resolveLLVMType(param->getType()));
    }

    llvm::FunctionType* funcType = llvm::FunctionType::get(returnType, paramTypes, isVarArg);
    llvm::Function* function = nullptr;

    // Not a library symbol: the backend defines it once `main` exists (for code that must start the program
    // itself, like the Android activity glue).
    if (externName == "__omogi_run_program") {
        function = llvm::Function::Create(funcType, llvm::Function::ExternalLinkage, externName,
                                          currentModule ? &*currentModule : &*Module);
        activeScope->set(name, function);
        activeScope->set(externName, function);
        return function;
    }

    if (noOS) {
        function = llvm::Function::Create(funcType, llvm::Function::ExternalLinkage, externName,
                                          currentModule ? &*currentModule : &*Module);
        function->addFnAttr("os.cextern");
        if (wasm && (!genericStatic.empty() || !genericDynamic.empty())) {
            // A library the extern names (a wasm static archive) goes on the link line.
            LinkDependencies::LibraryInfo info;
            info.name = info.path = !genericStatic.empty() ? genericStatic : genericDynamic;
            linkerDependencies.addRequiredLibrary(info.name, info);
        }
        if (cabiArch(Module->getTargetTriple())) function = cabiWrap(function, false);
        activeScope->set(name, function);
        activeScope->set(externName, function);
        return function;
    }

    // Enhanced resolver selection logic
    auto tryAddResolver = [&](const std::string& libPath, auto&& resolverFactory) -> ExternalFunctionResolver* {
        if (resolvers.find(libPath) == resolvers.end()) {
            try {
                addExternalResolver(libPath, resolverFactory());
            } catch (const std::exception& e) {
                console.reportError(Console::SEMANTIC_ERROR, "Failed to add resolver for " + libPath + ": " + e.what(), func->getSpan());
                return nullptr;
            }
        }
        auto it = resolvers.find(libPath);
        return (it != resolvers.end()) ? it->second.get() : nullptr;
    };
    
    // Helper function to check if a library is a system library that doesn't need copying
    auto isSystemLibrary = [&](const std::string& libPath) -> bool {
        if (libPath.empty() || libPath == "C") return true;
        
        // System libraries based on OS
        if (targetOS == TargetOS::Windows) {
            std::string filename = libPath;
            size_t lastSlash = libPath.find_last_of("/\\");
            if (lastSlash != std::string::npos) {
                filename = libPath.substr(lastSlash + 1);
            }
            
            // Convert to lowercase for comparison
            std::transform(filename.begin(), filename.end(), filename.begin(), ::tolower);
            
            // Windows system DLLs that are always available
            return filename == "kernel32.dll" || filename == "user32.dll" || 
                   filename == "gdi32.dll" || filename == "msvcrt.dll" ||
                   filename == "advapi32.dll" || filename == "shell32.dll" ||
                   filename == "ole32.dll" || filename == "oleaut32.dll" ||
                   filename == "winmm.dll" || filename == "ws2_32.dll" ||
                   filename == "vulkan-1.dll" || filename == "opengl32.dll";
        }
        
        // For Unix-like systems, check if it's a system library path
        return libPath.find("/lib/") != std::string::npos || 
               libPath.find("/usr/lib/") != std::string::npos ||
               libPath.find("/usr/local/lib/") != std::string::npos ||
               libPath == "libc.so" || libPath == "libm.so" || 
               libPath == "libpthread.so" || libPath == "libdl.so";
    };
    
    // Helper function to create directories recursively
    std::function<bool(const std::string&)> createDirectoryRecursive = [&](const std::string& path) -> bool {
        if (path.empty()) return true;
        
        // Check if directory already exists
        struct stat st;
        if (stat(path.c_str(), &st) == 0) {
        #ifdef _WIN32
            if (st.st_mode & _S_IFDIR) {
                return true;
            }
        #else
            if (S_ISDIR(st.st_mode)) {
                return true;
            }
        #endif
        }
        
        // Find parent directory
        size_t lastSlash = path.find_last_of("/\\");
        if (lastSlash != std::string::npos) {
            std::string parent = path.substr(0, lastSlash);
            if (!createDirectoryRecursive(parent)) {
                return false;
            }
        }
        
        // Create this directory
        #ifdef _WIN32
            return CreateDirectoryA(path.c_str(), NULL) != 0 || GetLastError() == ERROR_ALREADY_EXISTS;
        #else
            return mkdir(path.c_str(), 0755) == 0 || errno == EEXIST;
        #endif
    };
    
    // Helper function to copy DLL to output directory if needed
    auto copyDllToOutputDir = [&](const std::string& dllPath) -> std::string {
        if (isSystemLibrary(dllPath)) {
            return dllPath; // Don't copy system libraries
        }
        
        // Extract filename from full path
        std::string filename = dllPath;
        size_t lastSlash = dllPath.find_last_of("/\\");
        if (lastSlash != std::string::npos) {
            filename = dllPath.substr(lastSlash + 1);
        }
        
        // Get output directory from config
        std::string outputDir = configs.outputPath;
        if (outputDir.empty()) {
            outputDir = "."; // Default to current directory
        }
        
        // Remove filename from outputPath if it contains one
        size_t lastDot = outputDir.find_last_of(".");
        size_t lastSlashInOutput = outputDir.find_last_of("/\\");
        std::error_code dirError;
        const bool namesFile = !std::filesystem::is_directory(outputDir, dirError);   // `-o app` has no extension
        if (namesFile && (!configs.outputPath.empty() || lastDot != std::string::npos)) {
            // outputPath contains a filename, extract directory
            if (lastSlashInOutput != std::string::npos) {
                outputDir = outputDir.substr(0, lastSlashInOutput);
            } else {
                outputDir = ".";
            }
        }
        
        // Create output directory if it doesn't exist
        if (!createDirectoryRecursive(outputDir)) {
            console.reportError(Console::IO_ERROR, "Failed to create output directory: " + outputDir, func->getSpan());
            return dllPath;
        }
        
        std::string destPath = outputDir + "/" + filename;
        
        // Check if DLL already exists in output directory
        if (fileExists(destPath)) {
            return destPath; // Already exists, use it
        }
        
        // Check if source DLL exists
        if (!fileExists(dllPath)) {
            return dllPath; // Return original path, let error handling deal with it
        }
        
        // Copy DLL to output directory
        try {
            std::ifstream src(dllPath, std::ios::binary);
            if (!src.is_open()) {
                console.reportError(Console::IO_ERROR, "Failed to open source DLL: " + dllPath, func->getSpan());
                return dllPath;
            }
            
            std::ofstream dest(destPath, std::ios::binary);
            if (!dest.is_open()) {
                console.reportError(Console::IO_ERROR, "Failed to create destination DLL: " + destPath, func->getSpan());
                return dllPath;
            }
            
            dest << src.rdbuf();
            src.close();
            dest.close();
            
            if (configs.diagnostics.verbose) console.info("Copied DLL: " + dllPath + " -> " + destPath);
            return destPath;
            
        } catch (const std::exception& e) {
            console.reportError(Console::IO_ERROR, "Failed to copy DLL " + dllPath + " to " + destPath + ": " + e.what(), func->getSpan());
            return dllPath;
        }
    };
    
    // Helper function to delete copied DLL if it's not needed
    auto deleteUnusedDll = [&](const std::string& dllPath) -> void {
        if (isSystemLibrary(dllPath) || dllPath.empty()) {
            return; // Don't delete system libraries
        }
        
        // Extract filename from full path
        std::string filename = dllPath;
        size_t lastSlash = dllPath.find_last_of("/\\");
        if (lastSlash != std::string::npos) {
            filename = dllPath.substr(lastSlash + 1);
        }
        
        // Get output directory from config
        std::string outputDir = configs.outputPath;
        if (outputDir.empty()) {
            outputDir = ".";
        }
        
        // Remove filename from outputPath if it contains one
        size_t lastDot = outputDir.find_last_of(".");
        size_t lastSlashInOutput = outputDir.find_last_of("/\\");
        if (lastDot != std::string::npos && (lastSlashInOutput == std::string::npos || lastDot > lastSlashInOutput)) {
            if (lastSlashInOutput != std::string::npos) {
                outputDir = outputDir.substr(0, lastSlashInOutput);
            } else {
                outputDir = ".";
            }
        }
        
        std::string destPath = outputDir + "/" + filename;
        
        // Only delete if it exists and is different from the original path
        if (fileExists(destPath) && destPath != dllPath) {
            try {
                std::remove(destPath.c_str());
                if (configs.diagnostics.verbose) console.info("Deleted unused DLL: " + destPath);
            } catch (const std::exception& e) {
                console.reportError(Console::IO_ERROR, "Failed to delete unused DLL " + destPath + ": " + e.what(), func->getSpan());
            }
        }
    };
    
    // A header often declares more than its library exports (optional features, platform-only
    // functions). Those declarations are skipped here; a call to one is reported where it happens.
    const bool fromHeader = func->getSpan().start.filePath.rfind("<ffi:", 0) == 0;
    auto skipMissing = [&](const std::string& where) -> llvm::Function* {
        const std::string reason = "'" + externName + "' is declared in a C header but " + where;
        missingHeaderExterns[externName] = reason;
        missingHeaderExterns[name] = reason;
        return nullptr;
    };
    // Checked before the resolvers run, because they report a missing symbol as an error.
    if (fromHeader && targetRunsOnHost(targetOS)) {
        const bool useStatic = configs.mode != CompileMode::JIT && !genericStatic.empty() && fileExists(genericStatic);
        if (useStatic) {
            if (!ExternalFunctionResolver::isSystemLibrary(genericStatic) &&
                !symbolExistsInStaticLib(genericStatic, externName))
                return skipMissing("'" + genericStatic + "' does not contain it");
        } else if (!genericDynamic.empty()) {
            const std::string libPath = DynamicLibraryResolver::normalizePath(genericDynamic);
            if (!libPath.empty()) {
                // A library that fails to load is left to the resolver, which explains why.
                std::string loadError;
                auto lib = llvm::sys::DynamicLibrary::getPermanentLibrary(libPath.c_str(), &loadError);
                if (lib.isValid() && !lib.getAddressOfSymbol(externName.c_str()))
                    return skipMissing("'" + genericDynamic + "' does not export it");
            }
        }
    }

    if (configs.mode == CompileMode::JIT) {
        if (genericDynamic.empty() && genericStatic.empty()) {
            // Linkage-only extern (`extern "C" fn snprintf(...)` without a library).
            // Use CStdLibResolver, which searches the process image (msvcrt.dll is always loaded).
            auto resolver = tryAddResolver("<process>", [&]() {
                return std::make_unique<CStdLibResolver>();
            });
            if (resolver) {
                function = resolver->resolve(*this, externName, funcType, linkerDependencies);
            }
        } else if (!isBareLibraryName(genericDynamic) &&
                   !fileExists(genericDynamic) &&
                   (resolvers.find(genericDynamic) == resolvers.end()) &&
                   genericDynamic != "C") {
            // existing missing-library reporting
            static std::unordered_set<std::string> reportedMissingLibs;
            if (reportedMissingLibs.insert(genericDynamic).second) {
                console.reportError(Console::LINK_ERROR, "Dynamic library '" + genericDynamic +
                                     "' was not found (first needed by function '" + name + "').",
                                     func->getSpan());
            }
            return nullptr;
        } else {
            auto resolver = tryAddResolver(genericDynamic, [&]() {
                return std::make_unique<DynamicLibraryResolver>(genericDynamic);
            });
            if (resolver) {
                function = resolver->resolve(*this, externName, funcType, linkerDependencies);
            }
        }
    } else {
        // AOT mode - enhanced static/dynamic library handling with dynamic Windows API detection
        bool staticExists = !genericStatic.empty() && fileExists(genericStatic);
        bool dynamicExists = !genericDynamic.empty() &&
                             (fileExists(genericDynamic) || isBareLibraryName(genericDynamic));
        
        // Store original dynamic path for potential cleanup
        std::string originalDynamicPath = genericDynamic;
        std::string copiedDynamicPath;
        bool dynamicWasCopied = false;
        bool resolvedWithStatic = false;

        // Linkage-only externs the Windows CRTs don't export (UCRT's snprintf is an inline
        // header wrapper). The JIT uses an engine-side shim (os_snprintf); an AOT binary has
        // no such shim, so declare the real symbol and let the linker take it from the
        // MinGW runtime (libmingwex provides snprintf / vsnprintf).
        if (!staticExists && !dynamicExists && genericStatic.empty() && genericDynamic.empty() &&
            (externName == "snprintf" || externName == "vsnprintf" ||
             externName == "sprintf"  || externName == "vsprintf")) {
            function = Module->getFunction(externName);
            if (!function) {
                function = llvm::Function::Create(funcType, llvm::Function::ExternalLinkage,
                                                  externName, Module.get());
            }
        }

        // Android target, no library listed: NDK system libraries (liblog, libandroid, libvulkan,
        // libEGL, ...) are chosen by symbol name and added to the link line as -l flags. The host OS
        // does not matter, so this also works when cross-compiling from Windows.
        if (!function && !staticExists && !dynamicExists &&
            genericStatic.empty() && genericDynamic.empty() &&
            targetOS == TargetOS::Android) {
            auto resolver = tryAddResolver("<android>", [&]() -> std::unique_ptr<ExternalFunctionResolver> {
                return std::make_unique<AndroidResolver>();
            });
            if (resolver) {
                function = resolver->resolve(*this, externName, funcType, linkerDependencies);
            }
        }

        if (!function && !staticExists && !dynamicExists &&
            genericStatic.empty() && genericDynamic.empty() &&
            (targetOS == TargetOS::Linux || targetOS == TargetOS::Android || targetOS == TargetOS::MacOS)) {
            // A linkage-only `extern "C"` on these targets is trusted: the symbol is declared and the target's own
            // linker (the NDK clang for Android, with --no-undefined) binds it or reports it as undefined. The host
            // cannot answer for the target's libc (msvcrt has no fseeko, ftello, fdopen, pthread_*), so a host-side
            // name list only ever lagged behind what the platform modules declare. Names that matter for -l flags
            // (NDK libraries such as liblog) were already handled by AndroidResolver above.
            function = llvm::Function::Create(funcType, llvm::Function::ExternalLinkage,
                                              externName, Module.get());
        }

        if (!function && !staticExists && !dynamicExists) {
            // Try common system libraries as fallback - user should provide explicit paths
            if (CStdLibResolver::isCStdLibFunction(externName)) {
                if (targetOS == TargetOS::Windows) {
                    genericStatic = "msvcrt.lib";
                    genericDynamic = "msvcrt.dll";
                } else {
                    genericStatic = "libc.a";
                    genericDynamic = "libc.so";
                }
                staticExists = true;
                dynamicExists = true;
            }
            // For Windows API functions, try to auto-detect the library
            else if (targetOS == TargetOS::Windows && WindowsAPIResolver::isLikelyWindowsAPIFunction(externName)) {
                // Get the likely library name for this function
                std::string detectedLib = WindowsAPIResolver::getRequiredLibraryForFunction(externName);
                genericStatic = detectedLib + ".lib";
                genericDynamic = detectedLib + ".dll";
                staticExists = true;
                dynamicExists = true;
                if (configs.diagnostics.verbose) console.info("Auto-detected Windows API function '" + externName + "' in library: " + detectedLib);
            }
        }

        // Try static library first
        if (staticExists) {
            // Skip symbol existence check for Windows system libraries
            bool isWindowsSystemLib = (targetOS == TargetOS::Windows) && 
                                     WindowsAPIResolver::isWindowsSystemLibrary(genericStatic);
            if (!isWindowsSystemLib && !ExternalFunctionResolver::isSystemLibrary(genericStatic) && 
                !symbolExistsInStaticLib(genericStatic, externName)) {
                console.reportError(Console::LINK_ERROR, "Symbol '" + externName + "' not found in static library: " + genericStatic, func->getSpan());
                staticExists = false; // Mark as not usable
            } else {
                auto resolver = tryAddResolver(genericStatic, [&]() -> std::unique_ptr<ExternalFunctionResolver> {
                    if (CStdLibResolver::isCStdLibFunction(externName)) {
                        return std::make_unique<CStdLibResolver>();
                    } else if (targetOS == TargetOS::Windows && WindowsAPIResolver::isWindowsSystemLibrary(genericStatic)) {
                        // Create a resolver that knows about the specific library
                        return std::make_unique<WindowsAPIResolver>(genericStatic);
                    } else {
                        return std::make_unique<StaticLibraryResolver>(genericStatic);
                    }
                });

                if (resolver) {
                    function = resolver->resolve(*this, externName, funcType, linkerDependencies);
                    if (function) {
                        resolvedWithStatic = true;
                    }
                }
            }
        }

        // If static resolution failed, try dynamic library
        if (!function && dynamicExists && !targetRunsOnHost(targetOS)) {
            // Cross target: never load the library into the host process (a Linux "m" or
            // "pthread" can not be LoadLibrary'd on Windows). Declare the symbol and record
            // the library so the backend passes it to the target linker as a -l flag.
            function = Module->getFunction(externName);
            if (!function) {
                function = llvm::Function::Create(funcType, llvm::Function::ExternalLinkage,
                                                  externName, Module.get());
            }
            LinkDependencies::LibraryInfo info;
            info.name = genericDynamic;
            info.path = genericDynamic;
            linkerDependencies.addRequiredLibrary(genericDynamic, info);
        } else if (!function && dynamicExists) {
            // Copy dynamic library to output directory for AOT mode
            copiedDynamicPath = copyDllToOutputDir(genericDynamic);
            dynamicWasCopied = (copiedDynamicPath != genericDynamic);
            
            auto resolver = tryAddResolver(originalDynamicPath, [&]() -> std::unique_ptr<ExternalFunctionResolver> {
                // Always use DynamicLibraryResolver for dynamic libraries
                return std::make_unique<DynamicLibraryResolver>(originalDynamicPath);
            });

            if (resolver) {
                // For dynamic libraries, don't add linker dependencies
                function = resolver->resolve(*this, externName, funcType, linkerDependencies);
                
                // If dynamic resolution failed after copying, clean up the copied DLL
                if (!function && dynamicWasCopied) {
                    deleteUnusedDll(originalDynamicPath);
                }
            } else if (dynamicWasCopied) {
                // If resolver creation failed after copying, clean up the copied DLL
                deleteUnusedDll(originalDynamicPath);
            }
        }
        
        // If we successfully resolved with static library but had copied a dynamic library earlier, clean it up
        if (resolvedWithStatic && dynamicWasCopied) {
            deleteUnusedDll(originalDynamicPath);
        }
    }

    if (!function && fromHeader && genericStatic.empty() && genericDynamic.empty()) {
        return skipMissing("no linked library exports it");
    }

    // Cross-building for Windows: the lookups above can only search this computer's libraries, which don't have
    // Windows functions such as __acrt_iob_func. Declare it and let the Windows linker find it (or report it).
    if (!function && targetOS == TargetOS::Windows && !targetRunsOnHost(targetOS) &&
        genericStatic.empty() && genericDynamic.empty()) {
        function = llvm::dyn_cast<llvm::Function>(Module->getOrInsertFunction(externName, funcType).getCallee());
    }

    if (!function) {
        if (targetOS != TargetOS::Windows && WindowsAPIResolver::isLikelyWindowsAPIFunction(externName)) {
            console.reportError(Console::LINK_ERROR,
                "'" + externName + "' is a Windows API function and does not exist on target " +
                std::string(targetOSDisplayName(targetOS)) +
                ". Use the platform module for this target instead of declaring it directly.",
                func->getSpan());
            return nullptr;
        }
        console.reportError(Console::LINK_ERROR, "Failed to resolve external function: " + externName + 
                     " (searched in static: '" + genericStatic + 
                     "', dynamic: '" + genericDynamic + "')" +
                     (targetOS != TargetOS::Windows
                          ? std::string("; target is ") + targetOSDisplayName(targetOS) +
                            ", and the declaration may be Windows-only"
                          : std::string()),
                     func->getSpan());
        return nullptr;
    }

    const llvm::Triple& triple = Module->getTargetTriple();
    function->addFnAttr("os.cextern");
    if (cabiArch(triple)) function = cabiWrap(function, triple.isOSWindows());

    // Register under the mangled name (e.g. "fabs(Double)") for CallExpression's
    // callee lookup.
    activeScope->set(name, function);

    // Also register under the bare / extern name so `createCall` can find it
    // when called with either name form.
    if (!externName.empty() && externName != name) {
        activeScope->set(externName, function);
    }
    return function;
}

llvm::Function* IRGenerator::createIntrinsicFunction( 
    const std::string& name,
    const std::string& intrinsicName,
    llvm::Type* returnType
) {
    DEBUG_LOG("Creating intrinsic function by name: " + intrinsicName);

    // Look up the intrinsic ID by name
    llvm::Intrinsic::ID intrinsicID = llvm::Intrinsic::lookupIntrinsicID(intrinsicName);
    if (intrinsicID == llvm::Intrinsic::not_intrinsic) {
        console.reportError(Console::LINK_ERROR, "Unknown intrinsic function: " + intrinsicName, FileSpan{});
        return nullptr;
    }

    // Get the intrinsic function declaration passing only the return type
    llvm::Function* intrinsicFunc = llvm::Intrinsic::getOrInsertDeclaration(
        currentModule,
        intrinsicID,
        { returnType }
    );

    if (!intrinsicFunc) {
        console.reportError(Console::LINK_ERROR, "Failed to declare intrinsic: " + name, FileSpan{});
        return nullptr;
    }

    // Register it in the current scope (optional)
    activeScope->set(name, intrinsicFunc);
    DEBUG_LOG("Registered intrinsic in scope: " + intrinsicFunc->getName().str());

    return intrinsicFunc;
}

}