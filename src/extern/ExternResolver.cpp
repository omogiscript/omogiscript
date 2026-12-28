// engine/src/omogiscript/extern/ExternResolver.cpp
//
// Expands ExternHeaderBlock statements into real OmogiScript declarations.

#include <vector>
#include <omogiscript/extern/ExternResolver.h>
#include <omogiscript/extern/WrapperBuilder.h>
#include <omogiscript/Statements/FunctionStatement.h>
#include <omogiscript/Statements/Statement.h>
#include <omogiscript/Frontend/Lexer.h>
#include <omogiscript/Frontend/Parser.h>
#include <omogiscript/Driver/BuildCache.h>
#include <omogiscript/Toolchain/Toolchain.h>

#include <algorithm>
#include <iterator>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>

#ifdef _WIN32
#  ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#  endif
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  include <windows.h>
#else
#  include <dlfcn.h>
#endif

namespace fs = std::filesystem;

namespace Omogiscript {
namespace extern_support {

// =============================================================================
// Construction
// =============================================================================

ExternResolver::ExternResolver(ResolverConfig cfg, std::string sourceDir)
    : m_cfg(std::move(cfg))
    , m_sourceDir(std::move(sourceDir))
    , m_emitter(m_cfg.emitOpts)
{
    // OMOGISCRIPT_FFI_DEBUG=1 prints the generated declarations (same as debugPrint) without touching the CLI.
    if (const char* d = std::getenv("OMOGISCRIPT_FFI_DEBUG")) { if (*d && *d != '0') m_cfg.debugPrint = true; }
}

// =============================================================================
// File helpers
// =============================================================================

// Folders where installed C/C++ headers live, searched after the project's own.
static std::vector<fs::path> systemIncludeDirs() {
    std::vector<fs::path> dirs;
#ifdef _WIN32
    const char separator = ';';
#else
    const char separator = ':';
#endif
    for (const char* name : { "CPATH", "C_INCLUDE_PATH", "INCLUDE" }) {
        const char* value = std::getenv(name);
        if (!value) continue;
        std::stringstream list(value);
        for (std::string dir; std::getline(list, dir, separator);)
            if (!dir.empty()) dirs.emplace_back(dir);
    }
#ifdef _WIN32
    if (const char* prefix = std::getenv("MSYSTEM_PREFIX")) dirs.emplace_back(fs::path(prefix) / "include");
    for (const char* dir : { "C:/msys64/ucrt64/include", "C:/msys64/mingw64/include", "C:/msys64/clang64/include" })
        dirs.emplace_back(dir);
#else
    for (const char* dir : { "/usr/local/include", "/opt/homebrew/include", "/usr/include",
                             "/usr/include/x86_64-linux-gnu", "/usr/include/aarch64-linux-gnu" })
        dirs.emplace_back(dir);
#endif
    return dirs;
}

// Makes libraries installed by `oms lib add` visible to header search, libclang and library lookup.
static void useVcpkgLibraries() {
    std::error_code ec;
    const fs::path root = fs::current_path(ec) / "vcpkg_installed";
    static bool done = false;
    if (done || ec || !fs::is_directory(root, ec)) return;
    done = true;
    auto prepend = [](const char* name, const fs::path& dir) {
        const char* old = std::getenv(name);
#ifdef _WIN32
        const std::string value = dir.string() + (old ? ";" + std::string(old) : "");
        _putenv_s(name, value.c_str());
#else
        const std::string value = dir.string() + (old && *old ? ":" + std::string(old) : "");
        setenv(name, value.c_str(), 1);
#endif
    };
    for (fs::directory_iterator it(root, ec), end; !ec && it != end; it.increment(ec)) {
        std::error_code e;
        if (!fs::is_directory(it->path() / "include", e)) continue;
        prepend("CPATH", it->path() / "include");
#ifdef _WIN32
        prepend("PATH", it->path() / "bin");
#elif defined(__APPLE__)
        prepend("DYLD_LIBRARY_PATH", it->path() / "lib");
#else
        prepend("LD_LIBRARY_PATH", it->path() / "lib");
#endif
    }
}

std::string ExternResolver::findHeader(const std::string& hp) const {
    std::error_code ec;
    // True if the candidate exists; otherwise remembers it so creating it later forces a rebuild.
    auto found = [](const fs::path& p) {
        std::error_code e;
        if (fs::exists(p, e)) return true;
        BuildCache::global().recordMissing(p.string());
        return false;
    };

    // 1. absolute path
    {
        fs::path p(hp);
        if (p.is_absolute() && found(p)) return p.string();
    }
    // 2. relative to the .oms source file
    {
        fs::path p = fs::path(m_sourceDir) / hp;
        if (found(p)) return p.lexically_normal().string();
    }
    // 3. extra include directories, in order
    for (const auto& dir : m_cfg.includeDirs) {
        fs::path p = fs::path(dir) / hp;
        if (found(p)) return p.lexically_normal().string();
    }
    // 4. relative to the working directory (project root)
    {
        fs::path cwd = fs::current_path(ec);
        if (!ec) {
            fs::path p = cwd / hp;
            if (found(p)) return p.lexically_normal().string();
        }
    }
    // 5. anywhere under <cwd>/dependencies, matching the trailing path (e.g. "GLFW/glfw3.h" or "glfw3.h")
    {
        auto lower = [](std::string v) {
            std::transform(v.begin(), v.end(), v.begin(),
                           [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            return v;
        };
        const fs::path root = fs::current_path(ec) / "dependencies";
        const std::string wanted = lower(fs::path(hp).lexically_normal().generic_string());
        if (!wanted.empty()) BuildCache::global().recordTree(root.string());
        if (!wanted.empty() && fs::is_directory(root, ec)) {
            std::string best;
            fs::recursive_directory_iterator it(root, fs::directory_options::skip_permission_denied, ec), end;
            for (; !ec && it != end; it.increment(ec)) {
                std::error_code fec;
                if (!it->is_regular_file(fec)) continue;
                const std::string cand = lower(it->path().generic_string());
                const bool endsWith = cand.size() >= wanted.size() &&
                    cand.compare(cand.size() - wanted.size(), wanted.size(), wanted) == 0 &&
                    (cand.size() == wanted.size() || cand[cand.size() - wanted.size() - 1] == '/');
                if (endsWith) {
                    std::string full = fs::absolute(it->path(), fec).string();
                    if (best.empty() || full.size() < best.size()) best = full;
                }
            }
            if (!best.empty()) return best;
        }
    }
    // 6. installed headers: `extern "zlib.h", "z" { }`
    for (const auto& dir : systemIncludeDirs()) {
        fs::path p = dir / hp;
        if (found(p)) return p.lexically_normal().string();
    }
    return {};
}

std::string ExternResolver::readFile(const std::string& path) const {
    std::ifstream f(path, std::ios::in | std::ios::binary);
    if (!f) return {};
    std::ostringstream ss;
    ss << f.rdbuf();
    BuildCache::global().record(path);
    return ss.str();
}

// =============================================================================
// Generated .oms text -> statements
// =============================================================================

std::vector<std::shared_ptr<Statement>>
ExternResolver::parseOsText(const std::string& osSource,
                            const std::string& syntheticFilename,
                            const FileSpan& where) const {
    if (osSource.empty()) return {};

    try {
        Lexer  lexer(osSource, syntheticFilename.c_str());
        Parser parser(lexer);
        return parser.parse();
    } catch (const std::exception& e) {
        // The emitter produced something the parser rejects. Report it; do not
        // let an exception escape (callers are noexcept).
        console.reportError(
            Console::INTERNAL_ERROR,
            "Failed to parse OmogiScript generated from header '" + syntheticFilename + "': " + e.what(),
            "To resolve this:\n1. Re-run with --debug to print the generated declarations\n"
            "2. Check the header for constructs the FFI emitter does not support",
            where
        );
        return {};
    }
}

// The llvm-mingw root to parse with, installing it for a C++ header when no libclang can be found.
// Empty when another libclang is used. Must run before the first ClangHeaderParser::available().
static fs::path managedToolchain(const std::string& header) {
#ifdef _WIN32
    if (std::getenv("OMOGISCRIPT_LIBCLANG")) return {};
    char exe[MAX_PATH * 4];
    const DWORD n = GetModuleFileNameA(nullptr, exe, sizeof(exe));
    if (!n) return {};
    const fs::path exeDir = fs::path(std::string(exe, n)).parent_path();
    const fs::path bundled = Toolchain::defaultBundledDir({}, exeDir);
    const fs::path root = Toolchain::llvmMingwPath(bundled);
    const fs::path dll = root / "bin" / "libclang.dll";

    std::error_code ec;
    if (!fs::is_regular_file(dll, ec)) {
        const std::string ext = fs::path(header).extension().string();
        if (ext != ".hpp" && ext != ".hh" && ext != ".hxx") return {};
        if (fs::is_regular_file(exeDir / "libclang.dll", ec)) return {};
        if (HMODULE h = LoadLibraryA("libclang.dll")) { FreeLibrary(h); return {}; }
        static bool asked = false;   // ask once per run
        if (asked) return {};
        asked = true;
        if (Toolchain::setupCpp(bundled, false, std::cout, std::cin) != 0) return {};
    }
    _putenv_s("OMOGISCRIPT_LIBCLANG", dll.string().c_str());
    return root;
#else
    if (std::getenv("OMOGISCRIPT_LIBCLANG")) return {};

    // Distros and Apple often keep libclang outside the loader's search path.
    auto locate = []() -> fs::path {
        std::error_code ec;
        for (const char* p : { "/Library/Developer/CommandLineTools/usr/lib/libclang.dylib",
                               "/Applications/Xcode.app/Contents/Developer/Toolchains/XcodeDefault.xctoolchain/usr/lib/libclang.dylib",
                               "/opt/homebrew/opt/llvm/lib/libclang.dylib", "/usr/local/opt/llvm/lib/libclang.dylib",
                               "/usr/lib64/libclang.so", "/usr/lib/libclang.so" })
            if (fs::exists(p, ec)) return p;
        fs::path best;
        int bestVersion = 0;
        for (fs::directory_iterator it("/usr/lib", ec), end; !ec && it != end; it.increment(ec)) {
            const std::string name = it->path().filename().string();
            if (name.rfind("llvm", 0) != 0) continue;
            const fs::path so = it->path() / "lib" / "libclang.so";
            std::error_code e;
            const int version = std::atoi(name.c_str() + std::min<std::size_t>(5, name.size()));
            if (fs::exists(so, e) && (best.empty() || version > bestVersion)) { best = so; bestVersion = version; }
        }
        return best;
    };

    fs::path lib = locate();
    if (lib.empty()) {
        const std::string ext = fs::path(header).extension().string();
        if (ext != ".hpp" && ext != ".hh" && ext != ".hxx") return {};
        for (const char* n : { "libclang.so", "libclang.so.1" })
            if (void* h = dlopen(n, RTLD_LAZY | RTLD_LOCAL)) { dlclose(h); return {}; }
        static bool asked = false;   // ask once per run
        if (asked) return {};
        asked = true;
        if (Toolchain::setupCpp({}, false, std::cout, std::cin) != 0) return {};
        lib = locate();
    }
    if (!lib.empty()) setenv("OMOGISCRIPT_LIBCLANG", lib.string().c_str(), 0);
    return {};
#endif
}

// =============================================================================
// libclang backend
// =============================================================================

bool ExternResolver::parseWithClang(const std::string& fullPath, CHeaderResult& out) const {
    // Escape hatch for comparing the two parsers: OMOGISCRIPT_NO_CLANG=1 forces CHeaderParser.
    if (const char* nc = std::getenv("OMOGISCRIPT_NO_CLANG")) { if (*nc && *nc != '0') return false; }

    static fs::path managed;
    if (managed.empty()) managed = managedToolchain(fullPath);

    if (!ClangHeaderParser::available()) {
        if (m_cfg.debugPrint) {
            std::ostream& dbg = m_cfg.debugOut ? *m_cfg.debugOut : std::cout;
            dbg << "// [ExternResolver] libclang unavailable ("
                << ClangHeaderParser::unavailableReason()
                << "); using built-in CHeaderParser\n";
        }
        return false;
    }

    ClangHeaderParser::Options o;
    o.defines      = m_cfg.defines;
    o.extraArgs    = m_cfg.clangExtraArgs;
    o.toolchainDir = m_cfg.clangToolchainDir;
    o.forceCpp     = m_cfg.clangForceCpp;
    o.followProjectIncludes = m_cfg.clangFollowIncludes;
    if (!managed.empty()) {
        if (o.toolchainDir.empty()) o.toolchainDir = managed.string();
        const std::string ext = fs::path(fullPath).extension().string();
        if (m_cfg.clangForceCpp || ext == ".hpp" || ext == ".hh" || ext == ".hxx") {
            o.extraArgs.push_back("-stdlib++-isystem");
            o.extraArgs.push_back((managed / "include" / "c++" / "v1").string());
        }
    }

    // A header under dependencies/<lib>/ owns that whole library tree: its sibling headers are "project" headers.
    {
        std::error_code ec;
        const fs::path deps = fs::current_path(ec) / "dependencies";
        const fs::path abs  = fs::absolute(fullPath, ec);
        const fs::path rel  = abs.lexically_relative(deps);
        if (!ec && !rel.empty() && std::distance(rel.begin(), rel.end()) > 1) {
            const std::string first = rel.begin()->string();
            if (first != ".." && first != "." && first != "toolchain" && first != "llvm")
                o.ownedRoots.push_back((deps / first).string());
        }
    }

    // Mirror findHeader()'s search order so nested #includes resolve the same way.
    // (ClangHeaderParser already adds the header's own directory.)
    if (!m_sourceDir.empty()) o.includeDirs.push_back(m_sourceDir);
    for (const auto& d : m_cfg.includeDirs) o.includeDirs.push_back(d);
    {
        std::error_code ec;
        fs::path cwd = fs::current_path(ec);
        if (!ec) {
            o.includeDirs.push_back(cwd.string());
            fs::path deps = cwd / "dependencies";
            if (fs::is_directory(deps, ec)) o.includeDirs.push_back(deps.string());
        }
    }

    ClangHeaderParser cp(fullPath, std::move(o));
    CHeaderResult r;
    if (!cp.parse(r)) return false;

    // Track every file clang read so edits to nested includes invalidate the build cache.
    for (const auto& f : cp.includedFiles()) BuildCache::global().record(f);

    // An empty result (e.g. an umbrella header that only #includes others, or a failed
    // parse) lets the fallback parser try instead.
    const bool empty = r.functions.empty() && r.variables.empty() && r.structs.empty() &&
                       r.enums.empty() && r.typedefs.empty() && r.constants.empty();
    if (empty) return false;

    out = std::move(r);
    return true;
}

// =============================================================================
// Help for the built-in parser, used when libclang is not available
// =============================================================================
namespace {

// Replaces each `#include "file"` found next to the including header with that file's text (once per file), so the
// parser sees its macros and declarations. <...> includes are left alone.
std::string spliceIncludes(const std::string& source, const fs::path& dir, std::set<std::string>& seen, int depth = 0) {
    std::istringstream in(source);
    std::string out, line;
    while (std::getline(in, line)) {
        std::size_t i = line.find_first_not_of(" \t");
        if (depth < 32 && i != std::string::npos && line[i] == '#') {
            i = line.find_first_not_of(" \t", i + 1);
            if (i != std::string::npos && line.compare(i, 7, "include") == 0) {
                const std::size_t open = line.find_first_not_of(" \t", i + 7);
                const std::size_t close = open == std::string::npos ? open : line.find('"', open + 1);
                if (close != std::string::npos && line[open] == '"') {
                    const fs::path file = dir / line.substr(open + 1, close - open - 1);
                    std::ifstream f(file, std::ios::binary);
                    if (f) {
                        std::error_code ec;
                        if (seen.insert(fs::weakly_canonical(file, ec).string()).second) {
                            std::ostringstream text;
                            text << f.rdbuf();
                            BuildCache::global().record(file.string());
                            out += spliceIncludes(text.str(), file.parent_path(), seen, depth + 1);
                        }
                        continue;
                    }
                }
            }
        }
        out += line;
        out += '\n';
    }
    return out;
}

// Integer constant expressions, for array sizes: numbers, names of constants, sizeof(basic type),
// parentheses, unary - and the binary operators * / % + - << >>.
struct ConstExpr {
    const std::string& s;
    const std::map<std::string, long long>& names;
    std::size_t pos = 0;
    bool ok = true;

    bool eat(const char* token) {
        while (pos < s.size() && std::isspace(static_cast<unsigned char>(s[pos]))) ++pos;
        const std::string t = token;
        if (s.compare(pos, t.size(), t) != 0) return false;
        pos += t.size();
        return true;
    }
    std::string word() {
        eat("");
        const std::size_t start = pos;
        while (pos < s.size() && (std::isalnum(static_cast<unsigned char>(s[pos])) || s[pos] == '_')) ++pos;
        return s.substr(start, pos - start);
    }
    long long primary() {
        if (eat("-")) return -primary();
        if (eat("(")) { const long long v = shift(); ok = eat(")") && ok; return v; }
        const std::string w = word();
        if (w == "sizeof") {
            if (!eat("(")) { ok = false; return 0; }
            std::string type, part;
            while (!(part = word()).empty())
                if (part != "unsigned" && part != "signed") type += (type.empty() ? "" : " ") + part;
            const bool pointer = eat("*");
            ok = eat(")") && ok;
            if (pointer) return sizeof(void*);
            if (type == "char") return 1;
            if (type == "short" || type == "short int") return sizeof(short);
            if (type.empty() || type == "int") return sizeof(int);
            if (type == "long" || type == "long int") return sizeof(long);   // the host's, not a cross target's
            if (type == "long long" || type == "long long int") return 8;
            if (type == "float") return 4;
            if (type == "double") return 8;
            ok = false;
            return 0;
        }
        if (!w.empty() && std::isdigit(static_cast<unsigned char>(w[0]))) {
            char* end = nullptr;
            const long long v = std::strtoll(w.c_str(), &end, 0);
            while (*end == 'u' || *end == 'U' || *end == 'l' || *end == 'L') ++end;
            ok = ok && *end == '\0';
            return v;
        }
        const auto it = names.find(w);
        if (it == names.end()) { ok = false; return 0; }
        return it->second;
    }
    long long product() {
        long long v = primary();
        while (ok) {
            if (eat("*")) v *= primary();
            else if (eat("/")) { const long long d = primary(); if (d == 0) ok = false; else v /= d; }
            else if (eat("%")) { const long long d = primary(); if (d == 0) ok = false; else v %= d; }
            else break;
        }
        return v;
    }
    long long sum() {
        long long v = product();
        while (ok) {
            if (eat("+")) v += product();
            else if (eat("-")) v -= product();
            else break;
        }
        return v;
    }
    long long shift() {
        long long v = sum();
        while (ok) {
            const bool left = eat("<<");
            if (!left && !eat(">>")) break;
            const long long n = sum();
            if (n < 0 || n > 62) ok = false;
            else v = left ? v << n : v >> n;
        }
        return v;
    }
    bool evaluate(long long& out) {
        out = shift();
        eat("");
        return ok && pos == s.size();
    }
};

void foldArraySizes(CHeaderResult& r) {
    std::map<std::string, long long> names;
    long long value = 0;
    for (const auto& c : r.constants)
        if (ConstExpr{c.defaultValue, names}.evaluate(value)) names[c.name] = value;
    for (const auto& e : r.enums) {
        long long next = 0;
        for (const auto& [name, text] : e.enumerators) {
            if (!text.empty() && !ConstExpr{text, names}.evaluate(next)) break;
            names[name] = next++;
        }
    }
    auto fold = [&](CType& t) {
        long long size = 0;
        if (t.isArray && !t.arraySize.empty() && ConstExpr{t.arraySize, names}.evaluate(size) && size >= 0)
            t.arraySize = std::to_string(size);
    };
    for (auto& s : r.structs)
        for (auto& f : s.fields) fold(f.type);
    for (auto& v : r.variables) fold(v.type);
    for (auto& fn : r.functions)
        for (auto& p : fn.params) fold(p.type);
}

// Points each generated C++ function at its mangled symbol. `symbols` follows declaration order.
void bindSymbols(const std::vector<std::shared_ptr<Statement>>& nodes, const std::vector<std::string>& symbols,
                 std::size_t& next) {
    for (const auto& node : nodes) {
        if (auto block = std::dynamic_pointer_cast<BlockStatement>(node)) {
            bindSymbols(block->statements, symbols, next);
        } else if (auto fn = std::dynamic_pointer_cast<FunctionDeclaration>(node)) {
            if (next < symbols.size() && !symbols[next].empty()) fn->externName = symbols[next];
            ++next;
        }
    }
}

} // namespace

// =============================================================================
// expandOne
// =============================================================================

std::vector<std::shared_ptr<Statement>>
ExternResolver::expandOne(const ExternHeaderBlock& block) {
    std::vector<std::shared_ptr<Statement>> out;

    useVcpkgLibraries();
    for (const auto& hp : block.headerPaths) {
        const std::string fullPath = findHeader(hp);
        if (fullPath.empty()) {
            console.reportError(
                Console::INTERNAL_ERROR,
                "Header not found: '" + hp + "'",
                "To resolve this:\n1. Check the path in the extern declaration\n"
                "2. Use a path relative to the .oms file or an absolute path",
                block.getSpan()
            );
            continue;
        }

        CHeaderResult cResult;
        const bool usedClang = m_cfg.preferClang && parseWithClang(fullPath, cResult);

        if (!usedClang) {
            const std::string headerSrc = readFile(fullPath);
            if (headerSrc.empty()) {
                console.reportError(
                    Console::INTERNAL_ERROR,
                    "Could not read header: '" + fullPath + "'",
                    "To resolve this:\n1. Check file permissions\n2. Make sure the header is not empty",
                    block.getSpan()
                );
                continue;
            }

            std::set<std::string> seen;
            std::error_code ec;
            seen.insert(fs::weakly_canonical(fullPath, ec).string());
            CHeaderParser cParser(spliceIncludes(headerSrc, fs::path(fullPath).parent_path(), seen), fullPath);
            for (const auto& d : m_cfg.defines) cParser.addDefine(d.first, d.second);
            cResult = cParser.parse();
            foldArraySizes(cResult);
        }

        if (m_cfg.debugPrint) {
            std::ostream& dbg = m_cfg.debugOut ? *m_cfg.debugOut : std::cout;
            dbg << "// [ExternResolver] " << hp << " parsed with "
                << (usedClang ? "libclang" : "CHeaderParser") << '\n';
        }

        for (const auto& err : cResult.errors)
            { std::ostringstream ws; ws << "[ExternResolver] header warning (" << hp << "): " << err; console.reportWarning(ws.str(), FileSpan{}); }

        std::erase_if(cResult.typedefs, [&](const CTypedef& td) { return !m_aliases.insert(td.alias).second; });

        // C++ functions go through compiled wrappers; whatever cannot keeps the direct binding.
        WrapperResult wrappers;
        if (usedClang) {
            WrapperRequest request;
            request.header = fs::absolute(fullPath).string();
            request.includeDirs = m_cfg.includeDirs;
            if (!m_sourceDir.empty()) request.includeDirs.push_back(m_sourceDir);
            std::error_code ec;
            const fs::path cwd = fs::current_path(ec);
            request.includeDirs.push_back(cwd.string());
            if (fs::is_directory(cwd / "dependencies", ec)) request.includeDirs.push_back((cwd / "dependencies").string());
            request.defines = m_cfg.defines;
            request.libraries = block.libraryPaths;
            request.outDir = (cwd / ".omogiscript" / "wrappers").string();
            // Libraries from `oms lib add` need not be named in the extern line.
            for (fs::directory_iterator triplet(cwd / "vcpkg_installed", ec), end; !ec && triplet != end; triplet.increment(ec)) {
                std::error_code e;
                for (fs::directory_iterator lib(triplet->path() / "lib", e), last; !e && lib != last; lib.increment(e)) {
                    const std::string ext = lib->path().extension().string();
                    if (ext == ".a" || ext == ".so" || ext == ".dylib" || ext == ".lib")
                        request.searchLibraries.push_back(lib->path().string());
                }
            }
#ifdef _WIN32
            if (const char* clang = std::getenv("OMOGISCRIPT_LIBCLANG")) {
                const fs::path cxx = fs::path(clang).parent_path() / "clang++.exe";
                if (fs::exists(cxx, ec)) {
                    request.compiler = cxx.string();
                    // Wrappers linked to other libraries load llvm-mingw's runtime DLLs from here.
                    const char* path = std::getenv("PATH");
                    _putenv_s("PATH", (cxx.parent_path().string() + ";" + (path ? path : "")).c_str());
                }
            }
#endif
            wrappers = buildWrappers(cResult, request);
            if (!wrappers.skipped.empty()) {
                std::string names;
                for (const auto& name : wrappers.skipped) names += (names.empty() ? "" : ", ") + name;
                console.reportWarning("[ExternResolver] " + hp + ": no wrapper for " + names +
                                      " (if defined in a library, name it in the extern line; log: " + wrappers.log + ")", FileSpan{});
            }
            if (!wrappers.error.empty())
                console.reportWarning("[ExternResolver] " + hp + ": " + wrappers.error +
                                      "; references, inline functions and exception catching are unavailable", FileSpan{});
        }

        std::ostringstream oss;
        std::vector<std::string> symbols;
        m_emitter.emit(oss, cResult, block.libraryPaths, &symbols);
        if (!wrappers.library.empty()) {
            m_emitter.emit(oss, wrappers.functions, { wrappers.library }, &symbols);
            BuildCache::global().record(wrappers.library);
        }
        const std::string osText = oss.str();

        if (m_cfg.debugPrint) {
            std::ostream& dbg = m_cfg.debugOut ? *m_cfg.debugOut : std::cout;
            dbg << "\n// " << std::string(72, '=') << '\n'
                << "// [ExternResolver] generated .oms for: " << hp << '\n'
                << "// " << std::string(72, '=') << '\n'
                << osText << '\n';
        }

        auto nodes = parseOsText(osText, "<ffi:" + hp + ">", block.getSpan());
        std::size_t next = 0;
        bindSymbols(nodes, symbols, next);
        for (auto& n : nodes) out.push_back(std::move(n));
    }
    return out;
}

// =============================================================================
// expand
// =============================================================================

void ExternResolver::expand(std::vector<std::shared_ptr<Statement>>& statements) {
    m_aliases.clear();
    std::vector<std::shared_ptr<Statement>> result;
    result.reserve(statements.size() * 2);

    for (auto& stmt : statements) {
        if (!stmt) continue;

        auto block = std::dynamic_pointer_cast<ExternHeaderBlock>(stmt);
        if (block && !block->resolved) {
            block->resolved = true;          // set first: never expand twice
            result.push_back(stmt);          // keep the block itself
            auto generated = expandOne(*block);
            for (auto& g : generated) result.push_back(std::move(g));
        } else {
            result.push_back(std::move(stmt));
        }
    }
    statements = std::move(result);
}

} // namespace extern_support
} // namespace Omogiscript