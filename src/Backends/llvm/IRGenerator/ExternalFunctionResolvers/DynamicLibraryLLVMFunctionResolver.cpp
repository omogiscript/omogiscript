#include <fstream>
#include <vector>
#include <sstream>
#include <cstdlib>
#include <cctype>
#include <omogiscript/Backends/LLVM/IRGenerator.h>
#include <omogiscript/Backends/LLVM/LLVMExternalFunctionResolver.h>
#include <omogiscript/Backends/LLVM/ExternalFunctionResolvers/DynamicLibraryLLVMResolver.h>
#include <filesystem>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

namespace Omogiscript {
namespace {
// Directory containing the running engine executable ("" if unknown).
std::filesystem::path executableDir() {
    namespace fs = std::filesystem;
#ifdef _WIN32
    char buf[MAX_PATH * 4];
    DWORD n = GetModuleFileNameA(nullptr, buf, sizeof buf);
    if (n > 0 && n < sizeof buf) return fs::path(std::string(buf, n)).parent_path();
#elif defined(__linux__)
    std::error_code ec;
    auto p = fs::read_symlink("/proc/self/exe", ec);
    if (!ec) return p.parent_path();
#endif
    return {};
}

// Resolve a relative path by walking UP from `start` (e.g. bin/Debug-x/ -> bin/ -> project root)
// and returning the first ancestor where `rel` exists.
std::string findUpwards(std::filesystem::path start, const std::string& rel) {
    namespace fs = std::filesystem;
    std::error_code ec;
    for (; !start.empty(); ) {
        fs::path candidate = start / rel;
        if (fs::exists(candidate, ec)) return candidate.lexically_normal().string();
        fs::path parent = start.parent_path();
        if (parent == start) break;
        start = parent;
    }
    return {};
}
} // namespace

DynamicLibraryResolver::DynamicLibraryResolver(const std::string& libPath) 
    : libPath_(normalizePath(libPath)) {}

// Loading waits until a function is first resolved. Resolvers are registered for every
// bundled library at startup, and a program must not fail over one it never uses.
void DynamicLibraryResolver::load() {
    if (loadAttempted_) return;
    loadAttempted_ = true;

    // Linkage-only extern ("C", "C++"): there is no library to load.
    // Calling getPermanentLibrary("") is what produced the '' error on Windows.
    if (libPath_.empty()) return;

    namespace fs = std::filesystem;
    std::error_code ec;
    const bool hasDirectory = libPath_.find_first_of("/\\") != std::string::npos;
    const bool fileExists = fs::exists(libPath_, ec);

    // A path with a directory part that does not exist is a path problem
    // (usually a wrong working directory), not a missing-dependency problem.
    if (hasDirectory && !fileExists) {
        console.reportError(Console::LINK_ERROR,
            "Dynamic library not found: '" + libPath_ +
            "' (relative paths are resolved from the working directory: " +
            fs::current_path(ec).string() + ")", FileSpan{});
        return;
    }

    unsigned long preloadError = 0;
#ifdef _WIN32
    // LLVM loads with plain LoadLibrary, which does not search the DLL's own
    // folder for ITS dependencies (e.g. libcurl -> libssl/libcrypto/zlib).
    // Pre-load with LOAD_WITH_ALTERED_SEARCH_PATH so sibling DLLs are found.
    if (hasDirectory && fileExists && fs::path(libPath_).is_absolute()) {
        if (!LoadLibraryExA(libPath_.c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH)) {
            preloadError = GetLastError();
        }
    }
#endif

    std::string error;
    dynLib = llvm::sys::DynamicLibrary::getPermanentLibrary(libPath_.c_str(), &error);
    if (!dynLib.isValid()) {
        std::string msg = "Failed to load dynamic library '" + libPath_ + "': " + error;
        if (hasDirectory && fileExists) {
            msg += " (the file exists, so a DLL it depends on is probably missing or has the wrong architecture";
            if (preloadError) msg += "; Win32 error " + std::to_string(preloadError);
            msg += ")";
        }
        console.reportError(Console::LINK_ERROR, msg, FileSpan{});
    }
}

llvm::Function* DynamicLibraryResolver::resolve(IRGenerator& generator, const std::string& name, 
                                              llvm::FunctionType* funcType, LinkDependencies& deps) {
    load();

    // Always emit the declaration so the module stays valid and the JIT pre-flight
    // check (LLVMJITBackend) can refuse to run it, instead of a null call at runtime.
    llvm::Function* func = llvm::Function::Create(
        funcType, llvm::Function::ExternalLinkage, name, generator.getCurrentModule()
    );

    if (dynLib.isValid() && !dynLib.getAddressOfSymbol(name.c_str())) {
        console.reportError(Console::LINK_ERROR, "Symbol '" + name + "' does not exist in the library '" + libPath_ + "'.", FileSpan{});
    }
    
    // Linkage-only extern: nothing to hand to the linker.
    if (libPath_.empty()) return func;

    // Add library dependency
    LinkDependencies::LibraryInfo info;
    info.name = libPath_;
    info.path = libPath_;
    deps.addRequiredLibrary(libPath_, info);
    
    return func;
}

// `extern "zlib.h", "z"`: find the installed file for a library given by name only ("z" -> libz.so).
// Returns "" when nothing matches, so the system loader's own search still applies.
// On Linux some .so files (libm.so, libc.so) are text linker scripts, which cannot be loaded.
static bool isLoadableLibrary(const std::filesystem::path& file) {
    std::error_code ec;
    if (!std::filesystem::is_regular_file(file, ec)) return false;
#if defined(__linux__)
    char magic[4] = {};
    std::ifstream in(file, std::ios::binary);
    in.read(magic, 4);
    return in.gcount() == 4 && magic[0] == 0x7f && magic[1] == 'E' && magic[2] == 'L' && magic[3] == 'F';
#else
    return true;
#endif
}

static std::string findInstalledLibrary(const std::string& name) {
    namespace fs = std::filesystem;
    std::vector<fs::path> dirs;
#if defined(_WIN32)
    const char separator = ';';
    const std::string extension = ".dll";
    const char* variable = "PATH";
    if (const char* prefix = std::getenv("MSYSTEM_PREFIX")) dirs.emplace_back(fs::path(prefix) / "bin");
    for (const char* dir : { "C:/msys64/ucrt64/bin", "C:/msys64/mingw64/bin", "C:/msys64/clang64/bin" })
        dirs.emplace_back(dir);
#else
    const char separator = ':';
#if defined(__APPLE__)
    const std::string extension = ".dylib";
    const char* variable = "DYLD_LIBRARY_PATH";
#else
    const std::string extension = ".so";
    const char* variable = "LD_LIBRARY_PATH";
#endif
#endif
    if (const char* value = std::getenv(variable)) {
        std::stringstream list(value);
        for (std::string dir; std::getline(list, dir, separator);)
            if (!dir.empty()) dirs.emplace_back(dir);
    }
#if !defined(_WIN32)
    for (const char* dir : { "/usr/local/lib", "/opt/homebrew/lib", "/usr/lib/x86_64-linux-gnu",
                             "/usr/lib/aarch64-linux-gnu", "/usr/lib64", "/usr/lib" })
        dirs.emplace_back(dir);
#endif
    const bool hasPrefix = name.rfind("lib", 0) == 0;
    const std::string stem = hasPrefix ? name : "lib" + name;
    std::error_code ec;
    for (const auto& dir : dirs) {
        for (const std::string& file : { stem + extension, name + extension }) {
            if (isLoadableLibrary(dir / file)) return (dir / file).string();
        }
        // Only a versioned file is installed: libz.so.1, or libfoo-3.dll.
        std::string best;
#if defined(_WIN32)
        const std::string start = stem + "-", end = extension;
#elif defined(__APPLE__)
        const std::string start = stem + ".", end = extension;
#else
        const std::string start = stem + extension + ".", end;
#endif
        fs::directory_iterator it(dir, ec), last;
        for (; !ec && it != last; it.increment(ec)) {
            const std::string file = it->path().filename().string();
            if (file.size() > start.size() + end.size() && file.compare(0, start.size(), start) == 0 &&
                file.compare(file.size() - end.size(), end.size(), end) == 0 &&
                std::isdigit(static_cast<unsigned char>(file[start.size()])) && isLoadableLibrary(it->path()) &&
                (best.empty() || file.size() < best.size()))
                best = file;
        }
        if (!best.empty()) return (dir / best).string();
    }
    return "";
}

std::string DynamicLibraryResolver::normalizePath(const std::string& path) {
    // Linkage-only externs have no library path; don't append extensions to "".
    if (path.empty() || path == "C" || path == "C++" ||
        path == "c" || path == "c++") {
        return "";
    }
    // Logical system libraries: extern "@libm" { ... } picks the right file per platform, so one
    // std source file works everywhere. Returned as-is (bare names go through the system loader).
    //   @libm : the C math library      @libc : the C runtime
    if (!path.empty() && path[0] == '@') {
        const std::string logical = path.substr(1);
        PlatformInfo::Platform current = PlatformInfo::getCurrentPlatform();
        if (logical == "libm" || logical == "libc") {
            if (current == PlatformInfo::Windows) return "ucrtbase.dll";          // UCRT exports C99 math + CRT
            if (current == PlatformInfo::MacOS)   return "libSystem.B.dylib";     // libm/libc live in libSystem
            return logical == "libm" ? "libm.so.6" : "libc.so.6";                 // not "libm.so": that is a linker script on glibc
        }
        // Unknown logical name: fall through so the normal "library not found" error names it.
    }

    // Convert relative paths to absolute, handle platform-specific extensions
    std::string normalized = path;
    
    // Add platform-specific extension if not present
    PlatformInfo::Platform platform = PlatformInfo::getCurrentPlatform();
    if (platform == PlatformInfo::Windows && normalized.find(".dll") == std::string::npos) {
        normalized += ".dll";
    } else if (platform == PlatformInfo::MacOS && normalized.find(".dylib") == std::string::npos && 
               normalized.find(".so") == std::string::npos) {
        normalized += ".dylib";
    } else if (PlatformInfo::isUnixLike() && platform != PlatformInfo::MacOS && 
               normalized.find(".so") == std::string::npos) {
        normalized += ".so";
    }
    
    // Make paths with a directory part absolute, but only when the file exists.
    // Bare names ("kernel32.dll", "libc.so.6") must stay as-is so the system
    // loader can search for them.
    if (normalized.find_first_of("/\\") != std::string::npos) {
        namespace fs = std::filesystem;
        std::error_code ec;
        if (fs::path(normalized).is_absolute()) {
            if (fs::exists(normalized, ec)) normalized = fs::path(normalized).lexically_normal().string();
        } else {
            // 1) working directory (old behaviour)
            auto abs = fs::absolute(normalized, ec);
            if (!ec && fs::exists(abs, ec)) {
                normalized = abs.lexically_normal().string();
            } else {
                // 2) walk up from the engine executable: finds <project>/dependencies/...
                //    from <project>/bin/Debug-windows-x86_64/oms.exe
                std::string found = findUpwards(executableDir(), normalized);
                // 3) walk up from the working directory (when run from a subfolder)
                if (found.empty()) found = findUpwards(fs::current_path(ec), normalized);
                if (!found.empty()) normalized = found;
            }
        }
    }

    // A plain name with no folder or extension, and no such file beside the project.
    if (path.find_first_of("/\\.") == std::string::npos) {
        std::error_code ec;
        if (!std::filesystem::exists(normalized, ec)) {
            const std::string installed = findInstalledLibrary(path);
            if (!installed.empty()) return installed;
        }
    }

    return normalized;
}

} // namespace Omogiscript