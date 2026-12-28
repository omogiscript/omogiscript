#include <omogiscript/extern/WrapperBuilder.h>

#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <sstream>

namespace fs = std::filesystem;

namespace Omogiscript {
namespace extern_support {
namespace {

std::string quoted(const std::string& s) { return "\"" + s + "\""; }

bool run(std::string command) {
#ifdef _WIN32
    command = "\"" + command + "\"";   // cmd.exe strips one pair of quotes
#endif
    return std::system(command.c_str()) == 0;
}

std::string findCompiler(const std::string& preferred) {
    if (const char* c = std::getenv("OMOGISCRIPT_CXX"); c && *c) return c;
    if (!preferred.empty()) return preferred;
#ifdef _WIN32
    const char* quiet = " --version >NUL 2>&1";
#else
    const char* quiet = " --version >/dev/null 2>&1";
#endif
    for (const char* name : { "clang++", "g++", "c++" })
        if (run(name + std::string(quiet))) return name;
    return {};
}

// A reference crosses the boundary as a pointer.
void toPointer(CType& t) {
    if (!t.isRef) return;
    t.isRef = false;
    ++t.pointers;
}

} // namespace

WrapperResult buildWrappers(CHeaderResult& parsed, const WrapperRequest& request) {
    WrapperResult result;
    result.functions.filePath = parsed.filePath;
    result.functions.strictLinkage = parsed.strictLinkage;

    std::string stem = fs::path(request.header).stem().string();
    for (char& c : stem)
        if (!std::isalnum(static_cast<unsigned char>(c))) c = '_';
    if (stem.empty() || std::isdigit(static_cast<unsigned char>(stem[0]))) stem = "h_" + stem;

    // Symbols are looked up by name across every loaded library, so they carry the header's hash.
    const std::string tag = std::to_string(std::hash<std::string>{}(request.header));
    const std::string errorFunction = stem + "_cpp_error";

    std::ostringstream src;
    src << "#include <cstdio>\n#include <exception>\n#include <string>\n"
        << "#include \"" << fs::path(request.header).generic_string() << "\"\n"
        << R"(#ifdef _WIN32
#define OSW_API extern "C" __declspec(dllexport)
#else
#define OSW_API extern "C" __attribute__((visibility("default")))
#endif
namespace {
template <class T> using osw_id = T;
template <class T> struct osw_abi { using type = T; };
template <class T> struct osw_abi<T&> { using type = T*; };
thread_local std::string osw_error;
thread_local bool osw_failed = false;
void osw_fail(const char* where, const char* what) {
    osw_failed = true;
    osw_error = what;
    std::fprintf(stderr, "C++ exception in %s: %s\n", where, what);
}
}
)";

    std::vector<CFunctionDecl> rest;
    int count = 0;
    for (const auto& fn : parsed.functions) {
        if (!fn.wrappable || fn.name.empty() || fn.name[0] == '_') { rest.push_back(fn); continue; }

        const std::string symbol = "osw_" + tag + "_" + std::to_string(count++);
        const std::string qualified = (fn.ns.empty() ? "" : "::" + fn.ns) + "::" + fn.name;
        const bool isVoid = fn.cxxReturn == "void";
        const std::string abiReturn = "typename osw_abi<osw_id<" + fn.cxxReturn + ">>::type";

        std::string params, types, args;
        for (std::size_t i = 0; i < fn.params.size(); ++i) {
            const std::string name = "a" + std::to_string(i);
            const std::string type = "osw_id<" + fn.cxxParams[i] + ">";
            const std::string comma = i ? ", " : "";
            params += comma + "typename osw_abi<" + type + ">::type " + name;
            types  += comma + type;
            args   += comma + (fn.params[i].type.isRef ? "*" + name : name);
        }

        // The cast picks the exact overload, and taking the address makes inline functions exist.
        const std::string call = "static_cast<osw_id<" + fn.cxxReturn + "> (*)(" + types + ")>(&" +
                                 qualified + ")(" + args + ")";
        src << "OSW_API " << (isVoid ? "void" : abiReturn) << ' ' << symbol << '(' << params << ") {\n"
            << "    osw_failed = false;\n    try { "
            << (isVoid ? "" : "return ") << (fn.returnType.isRef ? "&" : "") << call << "; }\n"
            << "    catch (const std::exception& e) { osw_fail(\"" << fn.qualifiedName() << "\", e.what()); }\n"
            << "    catch (...) { osw_fail(\"" << fn.qualifiedName() << "\", \"unknown exception\"); }\n"
            << (isVoid ? "" : "    return {};\n") << "}\n";

        CFunctionDecl wrapped = fn;
        wrapped.symbol = symbol;
        wrapped.isInline = wrapped.isStatic = false;
        toPointer(wrapped.returnType);
        for (auto& p : wrapped.params) toPointer(p.type);
        result.functions.functions.push_back(std::move(wrapped));
    }
    if (!count) return result;

    // Null when the last wrapped call from this header succeeded.
    src << "OSW_API const char* " << errorFunction << "() { return osw_failed ? osw_error.c_str() : nullptr; }\n";
    CFunctionDecl error;
    error.name = errorFunction;
    error.symbol = errorFunction;
    error.returnType.base = "char";
    error.returnType.pointers = 1;
    result.functions.functions.push_back(std::move(error));

    auto fail = [&](const std::string& why) {
        result.error = why;
        result.functions.functions.clear();
        return result;
    };

    const std::string compiler = findCompiler(request.compiler);
    if (compiler.empty()) return fail("no C++ compiler found");

    std::error_code ec;
    const fs::path out = fs::absolute(request.outDir, ec);
    fs::create_directories(out, ec);
    if (ec) return fail("cannot create " + out.string());
#if defined(_WIN32)
    const char* extension = ".dll";
#elif defined(__APPLE__)
    const char* extension = ".dylib";
#else
    const char* extension = ".so";
#endif
    const fs::path source = out / (stem + "_" + tag + ".cpp");
    const fs::path library = out / (stem + "_" + tag + extension);
    std::ofstream(source, std::ios::binary) << src.str();

    std::string command = quoted(compiler) + " -std=c++20 -shared -O2";
#ifndef _WIN32
    command += " -fPIC";
#endif
    for (const auto& dir : request.includeDirs) command += " -I" + quoted(dir);
    for (const auto& [name, value] : request.defines) command += " -D" + quoted(name + "=" + value);
    command += " " + quoted(source.string()) + " -o " + quoted(library.string());

    bool linksSomething = false;
    for (const auto& lib : request.libraries) {
        if (fs::is_regular_file(lib, ec)) command += " " + quoted(fs::absolute(lib, ec).string());
        else if (lib.find_first_of("/\\.") == std::string::npos) command += " -l" + quoted(lib);
        else continue;
        linksSomething = true;
    }
#if defined(_WIN32)
    if (!linksSomething) command += " -static";   // no runtime DLLs to find at load time
#elif !defined(__APPLE__)
    command += " -Wl,-z,defs";                    // fail here, not at load time, on a missing symbol
#endif

    if (!run(command)) return fail("the C++ wrappers did not compile (source: " + source.string() + ")");

    result.library = library.generic_string();
    parsed.functions = std::move(rest);
    return result;
}

} // namespace extern_support
} // namespace Omogiscript
