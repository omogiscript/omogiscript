// src/Backends/llvm/WasmTarget.cpp
#include <omogiscript/Backends/LLVM/WasmTarget.h>
#include <omogiscript/Diagnostics/CompilationErrors.h>
#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/InstrTypes.h>
#include <llvm/IR/Instructions.h>
#include <cstdlib>
#include <cstring>
#include <filesystem>

namespace Omogiscript {
namespace {

namespace fs = std::filesystem;

bool usesZlib = false;   // set while lowering, read while linking

// The C functions whose signature has a size_t or long. First letter: the result; the rest: the parameters.
//   z = unsigned 32-bit on wasm32 (size_t, unsigned long)
//   s = signed 32-bit on wasm32 (ssize_t, long)
//   - = leave as declared
struct LibcSignature { const char* name; const char* types; };
constexpr LibcSignature kLibc[] = {
    {"malloc", "-z"},        {"calloc", "-zz"},        {"realloc", "--z"},       {"aligned_alloc", "-zz"},
    {"memcpy", "---z"},      {"memmove", "---z"},      {"memset", "---z"},       {"memcmp", "---z"},
    {"memchr", "---z"},      {"strlen", "z-"},         {"strnlen", "z-z"},       {"strncpy", "---z"},
    {"strncat", "---z"},     {"strncmp", "---z"},      {"strncasecmp", "---z"},  {"strndup", "--z"},
    {"strspn", "z--"},       {"strcspn", "z--"},       {"snprintf", "--z-"},     {"vsnprintf", "--z--"},
    {"fread", "z-zz-"},      {"fwrite", "z-zz-"},      {"read", "s--z"},         {"write", "s--z"},
    {"pread", "s--z-"},      {"pwrite", "s--z-"},      {"readlink", "s--z"},     {"getcwd", "--z"},
    {"qsort", "--zz-"},      {"bsearch", "---zz-"},    {"setvbuf", "----z"},     {"strftime", "z-z--"},
    {"strtol", "s---"},      {"strtoul", "z---"},      {"atol", "s-"},           {"labs", "ss"},
    {"ftell", "s-"},         {"fseek", "--s-"},        {"mbstowcs", "z--z"},     {"wcstombs", "z--z"},
    // zlib (uLong is 32-bit here)
    {"compress2", "----z-"}, {"uncompress", "----z"},    {"compressBound", "zz"},  {"crc32", "zz--"},
    {"adler32", "zz--"},
    {"send", "s--z-"},       {"recv", "s--z-"},        {"getline", "s---"},
};

llvm::Value* convert(llvm::IRBuilder<>& b, llvm::Value* v, llvm::Type* to, char kind) {
    if (v->getType() == to || !v->getType()->isIntegerTy() || !to->isIntegerTy()) return v;
    return b.CreateIntCast(v, to, kind == 's');
}

void adaptFunction(llvm::Module& m, llvm::Function* old, const char* types) {
    llvm::LLVMContext& ctx = m.getContext();
    llvm::FunctionType* oldType = old->getFunctionType();
    const size_t params = std::strlen(types) - 1;
    if (oldType->getNumParams() != params) return;   // not the C function: leave it for the linker to report

    auto fixed = [&](llvm::Type* t, char kind) -> llvm::Type* {
        return kind != '-' && t->isIntegerTy() ? llvm::Type::getInt32Ty(ctx) : t;
    };
    llvm::Type* result = fixed(oldType->getReturnType(), types[0]);
    std::vector<llvm::Type*> args;
    for (size_t i = 0; i < params; ++i) args.push_back(fixed(oldType->getParamType(i), types[i + 1]));
    llvm::FunctionType* newType = llvm::FunctionType::get(result, args, oldType->isVarArg());
    if (newType == oldType) return;

    const std::string name = old->getName().str();
    old->setName(name + ".wide");
    llvm::Function* real = llvm::Function::Create(newType, llvm::GlobalValue::ExternalLinkage, name, &m);
    real->setCallingConv(old->getCallingConv());

    // Direct calls: convert the arguments and the result in place (this also covers variadic calls).
    std::vector<llvm::CallBase*> calls;
    for (llvm::User* user : old->users())
        if (auto* call = llvm::dyn_cast<llvm::CallBase>(user);
            call && call->getCalledOperand() == old && llvm::isa<llvm::CallInst>(call))
            calls.push_back(call);
    for (llvm::CallBase* call : calls) {
        llvm::IRBuilder<> b(call);
        std::vector<llvm::Value*> converted;
        for (unsigned i = 0; i < call->arg_size(); ++i) {
            llvm::Value* v = call->getArgOperand(i);
            converted.push_back(i < params ? convert(b, v, args[i], types[i + 1]) : v);
        }
        llvm::CallInst* fresh = b.CreateCall(newType, real, converted);
        fresh->setDebugLoc(call->getDebugLoc());
        if (!call->getType()->isVoidTy())
            call->replaceAllUsesWith(convert(b, fresh, call->getType(), types[0]));
        call->eraseFromParent();
    }

    // Anything else holds the function's address and calls it with the declared signature: give it a thunk.
    if (!old->use_empty()) {
        if (oldType->isVarArg())
            throw CompilationFailed("WebAssembly: the address of '" + name + "' cannot be taken through a declaration "
                                     "with 64-bit sizes. Declare its size parameters as usize.");
        llvm::Function* thunk = llvm::Function::Create(oldType, llvm::GlobalValue::InternalLinkage, name + ".thunk", &m);
        llvm::IRBuilder<> b(llvm::BasicBlock::Create(ctx, "entry", thunk));
        std::vector<llvm::Value*> forwarded;
        for (size_t i = 0; i < params; ++i) forwarded.push_back(convert(b, thunk->getArg(i), args[i], types[i + 1]));
        llvm::CallInst* value = b.CreateCall(newType, real, forwarded);
        if (oldType->getReturnType()->isVoidTy()) b.CreateRetVoid();
        else b.CreateRet(convert(b, value, oldType->getReturnType(), types[0]));
        old->replaceAllUsesWith(thunk);
    }
    old->eraseFromParent();
}

} // namespace

bool lowerModuleForWasm(llvm::Module& m, bool renameMain) {
    llvm::Function* create = m.getFunction("pthread_create");
    const bool threads = create && create->isDeclaration() && !create->use_empty();

    for (const LibcSignature& sig : kLibc)
        if (llvm::Function* f = m.getFunction(sig.name); f && f->isDeclaration())
            adaptFunction(m, f, sig.types);

    for (const char* name : {"compress2", "uncompress", "compressBound", "crc32", "adler32"})
        if (llvm::Function* f = m.getFunction(name); f && f->isDeclaration() && !f->use_empty()) usesZlib = true;

    if (renameMain)
        if (llvm::Function* main = m.getFunction("main"); main && !main->isDeclaration())
            main->setName(main->arg_empty() ? "__main_void" : "__main_argc_argv");
    return threads;
}

namespace {

// Compiles the zlib sources that ship with OmogiScript and returns the object files, quoted for the linker.
std::string buildZlib(const std::string& sdk, const std::string& zlibDir, const std::string& outFile, bool threads) {
#ifdef _WIN32
    const fs::path clang = fs::path(sdk) / "bin" / "clang.exe";
#else
    const fs::path clang = fs::path(sdk) / "bin" / "clang";
#endif
    std::string objects;
    for (const char* unit : {"adler32", "compress", "crc32", "deflate", "inffast", "inflate", "inftrees", "trees",
                             "uncompr", "zutil"}) {
        const fs::path source = fs::path(zlibDir) / (std::string(unit) + ".c");
        if (!fs::is_regular_file(source))
            throw CompilationFailed("This program uses zlib, but its sources were not found: " + source.string());
        const std::string object = outFile + "." + unit + ".o";
        std::string cmd = "\"" + clang.string() + "\" --target=" + (threads ? "wasm32-wasip1-threads -pthread" : "wasm32-wasip1")
                          + " -O2 -c \"" + source.string() + "\" -o \"" + object + "\"";
#ifdef _WIN32
        cmd = "\"" + cmd + "\"";
#endif
        if (std::system(cmd.c_str()) != 0) throw CompilationFailed("Building zlib for WebAssembly failed.");
        objects += " \"" + object + "\"";
    }
    return objects;
}

} // namespace

void linkWasm(const std::string& sdk, const std::string& objFile, const std::string& outFile,
              const std::string& entry, const std::vector<std::string>& linkerFlags, bool threads,
              const std::string& zlibDir) {
    std::error_code ec;
#ifdef _WIN32
    const fs::path lld = fs::path(sdk) / "bin" / "wasm-ld.exe";
#else
    const fs::path lld = fs::path(sdk) / "bin" / "wasm-ld";
#endif
    const fs::path libDir = fs::path(sdk) / "share" / "wasi-sysroot" / "lib" / (threads ? "wasm32-wasip1-threads" : "wasm32-wasip1");
    fs::path builtins;
    for (const auto& version : fs::directory_iterator(fs::path(sdk) / "lib" / "clang", ec)) {
        const fs::path candidate = version.path() / "lib" / (threads ? "wasm32-unknown-wasip1-threads" : "wasm32-unknown-wasip1") / "libclang_rt.builtins.a";
        if (fs::is_regular_file(candidate, ec)) builtins = candidate;
    }
    const fs::path crt = libDir / (entry.empty() ? "crt1-command.o" : "crt1-reactor.o");
    if (builtins.empty() || !fs::is_regular_file(crt, ec))
        throw CompilationFailed("The wasi-sdk in " + sdk + " is incomplete. Run: oms --setup wasm");

    auto quoted = [](const fs::path& p) { return "\"" + p.string() + "\""; };
    // 8 MB of stack like a desktop program (the default is 64 KB), placed first so that an overflow traps
    // instead of writing over global data. A signature mismatch only warns and then traps at run time, so
    // it is made an error.
    std::string cmd = quoted(lld) + " -m wasm32 --fatal-warnings --stack-first -z stack-size=8388608";
    // Every thread is a new instance of the module sharing one memory, which the host creates.
    if (threads) cmd += " --shared-memory --import-memory --export-memory --max-memory=1073741824";
    if (!entry.empty()) cmd += " --no-entry --export=\"" + entry + "\"";
    const std::string zlib = usesZlib ? buildZlib(sdk, zlibDir, outFile, threads) : std::string();
    cmd += " " + quoted(crt) + " " + quoted(objFile) + zlib + " -L" + quoted(libDir);
    for (const auto& flag : linkerFlags) cmd += " " + flag;
    cmd += " -lc -lm -lwasi-emulated-signal -lwasi-emulated-process-clocks -lwasi-emulated-getpid "
           "-lwasi-emulated-mman " + quoted(builtins) + " -o " + quoted(outFile);
#ifdef _WIN32
    cmd = "\"" + cmd + "\"";   // cmd.exe strips one outer quote pair
#endif
    const int status = std::system(cmd.c_str());
    if (usesZlib)
        for (const char* unit : {"adler32", "compress", "crc32", "deflate", "inffast", "inflate", "inftrees", "trees",
                                 "uncompr", "zutil"})
            fs::remove(outFile + "." + unit + ".o", ec);
    if (status != 0)
        throw CompilationFailed("Linking for WebAssembly failed (wasm-ld's message is above). An undefined symbol or "
                                 "signature mismatch means an extern that WASI does not provide as declared.");
}

} // namespace Omogiscript
