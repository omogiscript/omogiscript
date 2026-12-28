#include <omogiscript/extern/WrapperBuilder.h>

#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <set>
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

bool isStringRef(const std::string& type) {
    return type == "const std::basic_string<char> &" || type == "const std::__cxx11::basic_string<char> &";
}

bool isStringValue(const std::string& type) {
    const std::string t = type.rfind("const ", 0) == 0 ? type.substr(6) : type;
    return t == "std::basic_string<char>" || t == "std::__cxx11::basic_string<char>";
}

std::string withoutConst(const std::string& type) {
    return type.rfind("const ", 0) == 0 ? type.substr(6) : type;
}

// "geo::Box<int *>" -> "geo_Box_int_p"
std::string identifier(const std::string& type) {
    std::string out;
    auto separate = [&] { if (!out.empty() && out.back() != '_') out += '_'; };
    for (char c : type) {
        if (std::isalnum(static_cast<unsigned char>(c)) || c == '_') out += c;
        else if (c == '*') { separate(); out += 'p'; }
        else if (c == '&') { separate(); out += 'r'; }
        else separate();
    }
    while (!out.empty() && out.back() == '_') out.pop_back();
    return out;
}

void toCString(CType& t) {
    t = CType{};
    t.base = "char";
    t.pointers = 1;
    t.qualifiers = { "const" };
}

std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream s;
    s << in.rdbuf();
    return s.str();
}

// "const int &" and friends: a reference to a built-in value, which scripts can bind directly.
bool isBuiltinRef(const std::string& type) {
    static const std::set<std::string> builtins = {
        "bool", "char", "signed char", "unsigned char", "short", "unsigned short", "int", "unsigned int",
        "long", "unsigned long", "long long", "unsigned long long", "float", "double" };
    if (type.size() < 3 || type.compare(type.size() - 2, 2, " &") != 0) return false;
    return builtins.count(withoutConst(type.substr(0, type.size() - 2))) != 0;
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
    src << "#include <cstdio>\n#include <exception>\n#include <stdexcept>\n#include <string>\n#include <type_traits>\n"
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
template <class T> T& osw_deref(T* p) {
    if (!p) throw std::invalid_argument("null object");
    return *p;
}
thread_local std::string osw_error;
thread_local bool osw_failed = false;
void osw_fail(const char* where, const char* what) {
    osw_failed = true;
    osw_error = what;
    std::fprintf(stderr, "C++ exception in %s: %s\n", where, what);
}
}
)";

    struct Wrapper {
        std::string   code;
        CFunctionDecl decl;    // what the script sees
        std::size_t   index;   // position in parsed.functions
        std::string   owned;   // class type the script must delete; empty if none
    };
    std::vector<Wrapper> wrappers;
    const std::string prelude = src.str();

    for (std::size_t index = 0; index < parsed.functions.size(); ++index) {
        const auto& fn = parsed.functions[index];
        if (!fn.wrappable || fn.name.empty() || fn.name[0] == '_') continue;

        const std::string symbol = "osw_" + tag + "_" + std::to_string(wrappers.size());
        const std::string qualified = (fn.ns.empty() ? "" : "::" + fn.ns) + "::" + fn.name;
        const bool isCtor = fn.isConstructor;
        const bool isMethod = !fn.selfClass.empty() && !isCtor && !fn.isStatic;
        const bool isVoid = !isCtor && fn.cxxReturn == "void";
        const bool stringValue = isStringValue(fn.cxxReturn);
        const bool stringReturn = stringValue || isStringRef(fn.cxxReturn);
        const std::string owned = isCtor ? fn.selfClass
                                : fn.classReturn ? withoutConst(fn.cxxReturn) : std::string();
        const std::string abiReturn = stringReturn ? std::string("const char*")
                                    : !owned.empty() ? "osw_id<" + owned + ">*"
                                    : "typename osw_abi<osw_id<" + fn.cxxReturn + ">>::type";

        std::string params, types, args;
        for (std::size_t i = 0; i < fn.params.size(); ++i) {
            const std::string name = "a" + std::to_string(i);
            const std::string type = "osw_id<" + fn.cxxParams[i] + ">";
            const std::string comma = i ? ", " : "";
            types += comma + type;
            if (isStringRef(fn.cxxParams[i]) || isStringValue(fn.cxxParams[i])) {
                params += comma + "const char* " + name;
                args   += comma + "std::string(" + name + " ? " + name + " : \"\")";
            } else if (fn.classParams[i]) {
                params += comma + type + "* " + name;
                args   += comma + "osw_deref(" + name + ")";   // the function gets its own copy
            } else {
                params += comma + "typename osw_abi<" + type + ">::type " + name;
                args   += comma + (fn.params[i].type.isRef ? "*" + name : name);
            }
        }

        // The cast picks the exact overload, and taking the address makes inline functions exist.
        // A method goes through a member pointer, which keeps virtual dispatch.
        const std::string cls = "osw_id<" + fn.selfClass + ">";
        const std::string result_ = "osw_id<" + fn.cxxReturn + ">";
        const std::string target = fn.selfClass.empty() ? qualified : cls + "::" + fn.name;
        std::string call;
        // A shorter form calls by name, so C++ fills in the defaults (a pointer cast needs every parameter).
        if (!isCtor && fn.dropped) {
            if (isMethod) {
                call = "osw_deref(self)." + fn.name + "(" + args + ")";
                params = cls + "* self" + (params.empty() ? "" : ", ") + params;
            } else {
                call = target + "(" + args + ")";
            }
        } else if (isCtor) {
            call = "new " + cls + "(" + args + ")";
        } else if (isMethod) {
            call = "(osw_deref(self).*static_cast<" + result_ + " (" + cls + "::*)(" + types + ")" +
                   (fn.isConst ? " const" : "") + ">(&" + target + "))(" + args + ")";
            params = cls + "* self" + (params.empty() ? "" : ", ") + params;
        } else {
            call = "static_cast<" + result_ + " (*)(" + types + ")>(&" + target + ")(" + args + ")";
        }
        std::ostringstream code;
        code << "OSW_API " << (isVoid ? "void" : abiReturn) << ' ' << symbol << '(' << params << ") {\n"
             << "    osw_failed = false;\n    try { " << (isVoid || stringValue ? "" : "return ");
        if (stringValue)        code << "static thread_local std::string r; r = " << call
                                     << "; return r.c_str()";
        else if (stringReturn)  code << call << ".c_str()";
        else if (isCtor)         code << call;
        else if (fn.classReturn) code << "new osw_id<" << owned << ">(" << call << ")";
        else              code << (fn.returnType.isRef ? "&" : "") << call;
        code << "; }\n"
             << "    catch (const std::exception& e) { osw_fail(\"" << fn.qualifiedName() << "\", e.what()); }\n"
             << "    catch (...) { osw_fail(\"" << fn.qualifiedName() << "\", \"unknown exception\"); }\n"
             << (isVoid ? "" : "    return {};\n") << "}\n";

        CFunctionDecl wrapped = fn;
        wrapped.symbol = symbol;
        wrapped.isInline = wrapped.isStatic = false;
        if (isCtor) { wrapped.returnType = fn.selfType; ++wrapped.returnType.pointers; }
        else if (stringReturn) toCString(wrapped.returnType);
        else if (fn.classReturn) ++wrapped.returnType.pointers;
        else              toPointer(wrapped.returnType);
        for (std::size_t i = 0; i < wrapped.params.size(); ++i) {
            if (isStringRef(fn.cxxParams[i]) || isStringValue(fn.cxxParams[i])) toCString(wrapped.params[i].type);
            else if (fn.classParams[i]) ++wrapped.params[i].type.pointers;
            else if (!isBuiltinRef(fn.cxxParams[i])) toPointer(wrapped.params[i].type);   // same ABI either way
        }
        if (!fn.selfClass.empty()) {
            // Scripts see a plain function: Class_new(...), Class_method(self, ...).
            wrapped.name = identifier(fn.classOwner) + "_" + (isCtor ? std::string("new") : fn.name);
            wrapped.classOwner.clear();
            wrapped.isConstructor = false;
            if (isMethod) {
                CParam self;
                self.name = "self";
                self.type = fn.selfType;
                ++self.type.pointers;
                wrapped.params.insert(wrapped.params.begin(), std::move(self));
            }
        }
        wrappers.push_back({ code.str(), std::move(wrapped), index, owned });
    }
    if (wrappers.empty()) return result;

    auto scriptKey = [](const CFunctionDecl& fn) {
        std::string key = fn.ns + "::" + fn.name + "(";
        for (const auto& p : fn.params) key += p.type.toString() + ",";
        return key;
    };
    std::map<std::string, int> uses;
    for (const auto& wrapper : wrappers) ++uses[scriptKey(wrapper.decl)];
    std::vector<std::string> renamed(wrappers.size());
    for (std::size_t i = 0; i < wrappers.size(); ++i) {
        const auto& original = parsed.functions[wrappers[i].index];
        if (uses[scriptKey(wrappers[i].decl)] < 2) continue;
        std::string suffix;
        for (const auto& type : original.cxxParams)
            if (type.find('<') != std::string::npos) {
                std::string plain = withoutConst(type);
                if (!plain.empty() && plain.back() == '&') plain.pop_back();
                suffix += "_" + identifier(plain);
            }
        if (!suffix.empty()) renamed[i] = wrappers[i].decl.name + suffix;
    }
    for (std::size_t i = 0; i < wrappers.size(); ++i)
        if (!renamed[i].empty()) wrappers[i].decl.name = renamed[i];

    // Null when the last wrapped call from this header succeeded.
    const std::string errorCode = "OSW_API const char* " + errorFunction +
                                  "() { return osw_failed ? osw_error.c_str() : nullptr; }\n";

    auto fail = [&](const std::string& why) {
        result.error = why;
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
    const std::string base = stem + "_" + tag;
    const fs::path source = out / (base + ".cpp");
    const fs::path log = out / (base + ".log");

    std::string flags = quoted(compiler) + " -std=c++20 -O2";
#ifndef _WIN32
    flags += " -fPIC";
#endif
    for (const auto& dir : request.includeDirs) flags += " -I" + quoted(dir);
    for (const auto& [name, value] : request.defines) flags += " -D" + quoted(name + "=" + value);

    std::string stamp;   // changes when a linked library file changes
    auto stampFile = [&](const fs::path& p) {
        std::error_code e;
        stamp += p.string() + std::to_string(fs::file_size(p, e));
        stamp += std::to_string(fs::last_write_time(p, e).time_since_epoch().count());
    };
    std::string named;
    for (const auto& lib : request.libraries) {
        if (fs::is_regular_file(lib, ec)) { named += " " + quoted(fs::absolute(lib, ec).string()); stampFile(lib); }
        else if (lib.find_first_of("/\\.") == std::string::npos) named += " -l" + quoted(lib);
    }

    // Tried in order: the named libraries, then the project's installed ones, then one called like the header.
    std::vector<std::string> linkSets{ named };
    if (!request.searchLibraries.empty()) {
        std::string found;
        for (const auto& lib : request.searchLibraries) {
            found += " " + quoted(lib);
            stampFile(lib);
#ifndef _WIN32
            found += " -Wl,-rpath," + quoted(fs::path(lib).parent_path().string());
#endif
        }
#if !defined(_WIN32) && !defined(__APPLE__)
        found = " -Wl,--start-group" + found + " -Wl,--end-group";
#endif
        linkSets.push_back(named + found);
    }
    linkSets.push_back(linkSets.back() + " -l" + quoted(fs::path(request.header).stem().string()));

    std::map<std::string, std::string> deleters;   // class type -> script name
    std::set<std::string> deleterNames;
    for (const auto& wrapper : wrappers) {
        if (wrapper.owned.empty() || deleters.count(wrapper.owned)) continue;
        const std::string plain = stem + "_delete_" + identifier(wrapper.owned);
        std::string name = plain;
        for (int n = 2; !deleterNames.insert(name).second; ++n) name = plain + "_" + std::to_string(n);
        deleters[wrapper.owned] = name;
    }
    auto deleterSymbol = [&](const std::string& name) { return "osw_" + tag + "_" + name; };
    auto ownedBy = [&](const std::vector<std::size_t>& chosen) {
        std::set<std::string> types;
        for (std::size_t i : chosen)
            if (!wrappers[i].owned.empty()) types.insert(wrappers[i].owned);
        return types;
    };

    auto writeSource = [&](const std::vector<std::size_t>& chosen) {
        std::ofstream file(source, std::ios::binary);
        file << prelude;
        for (std::size_t i : chosen) file << wrappers[i].code;
        for (const auto& type : ownedBy(chosen))
            file << "OSW_API void " << deleterSymbol(deleters[type]) << "(osw_id<" << type << ">* p) { delete p; }\n";
        file << errorCode;
    };
    std::vector<std::size_t> all(wrappers.size());
    for (std::size_t i = 0; i < all.size(); ++i) all[i] = i;

    // The cache key covers the preprocessed source, so an edit to any included header rebuilds.
    writeSource(all);
    const fs::path expanded = out / (base + ".ii");
    if (!run(flags + " -E " + quoted(source.string()) + " -o " + quoted(expanded.string()) +
             " 2>" + quoted(log.string()))) {
        result.log = log.string();
        return fail("the header could not be preprocessed (log: " + log.string() + ")");
    }
    std::string linkKey;
    for (const auto& set : linkSets) linkKey += set + '\n';
    const std::string key = std::to_string(std::hash<std::string>{}(readFile(expanded) + flags + linkKey + stamp));
    fs::remove(expanded, ec);

    const fs::path library = out / (base + "_" + key + extension);
    const fs::path skipList = out / (base + "_" + key + ".skip");

    std::vector<std::size_t> good;
    if (fs::is_regular_file(library, ec) && fs::is_regular_file(skipList, ec)) {
        std::set<std::size_t> skip;
        std::ifstream in(skipList);
        for (std::size_t i; in >> i;) skip.insert(i);
        for (std::size_t i : all)
            if (!skip.count(i)) good.push_back(i);
    } else {
        std::string link;
        auto build = [&](const std::vector<std::size_t>& chosen) {
            writeSource(chosen);
            std::string command = flags + " -shared " + quoted(source.string()) + " -o " + quoted(library.string()) + link;
#if defined(_WIN32)
            if (link.empty()) command += " -static";   // no runtime DLLs to find at load time
#elif defined(__APPLE__)
            command += " -Wl,-install_name,@rpath/" + library.filename().string();
#else
            // fail here, not at load time, on a missing symbol; the soname lets a moved AOT build find it
            command += " -Wl,-z,defs -Wl,-soname," + library.filename().string();
#endif
            return run(command + " 2>" + quoted(log.string()));
        };

        bool complete = false;
        for (const auto& set : linkSets) {
            link = set;
            if (build(all)) { complete = true; good = all; break; }
        }
        if (!complete) {
            // Keep the richest set of libraries that links at all, then halve until the bad wrappers are alone.
            for (auto it = linkSets.rbegin(); it != linkSets.rend(); ++it) {
                link = *it;
                if (build({})) break;
            }
            if (!build({})) return fail("the C++ wrappers did not compile (log: " + log.string() + ")");
            std::string firstError;
            std::function<void(const std::vector<std::size_t>&)> sift = [&](const std::vector<std::size_t>& part) {
                if (build(part)) { good.insert(good.end(), part.begin(), part.end()); return; }
                if (part.size() == 1) { if (firstError.empty()) firstError = readFile(log); return; }
                const auto middle = part.begin() + part.size() / 2;
                sift({ part.begin(), middle });
                sift({ middle, part.end() });
            };
            sift(all);
            const bool built = !good.empty() && build(good);
            std::ofstream(log, std::ios::binary) << firstError;
            if (!built) return fail("no C++ wrapper compiled and linked (log: " + log.string() + ")");
        }
        std::set<std::size_t> kept(good.begin(), good.end());
        std::ofstream skipOut(skipList);
        for (std::size_t i : all)
            if (!kept.count(i)) skipOut << i << '\n';
    }

    std::set<std::size_t> wrappedIndices;
    for (std::size_t i : good) {
        result.functions.functions.push_back(wrappers[i].decl);
        wrappedIndices.insert(wrappers[i].index);
    }
    std::set<std::size_t> kept(good.begin(), good.end());
    for (std::size_t i : all)
        if (!kept.count(i)) result.skipped.push_back(parsed.functions[wrappers[i].index].qualifiedName());
    if (!result.skipped.empty()) result.log = log.string();

    for (const auto& type : ownedBy(good)) {
        CFunctionDecl destroy;
        destroy.name = deleters[type];
        destroy.symbol = deleterSymbol(destroy.name);
        destroy.returnType.base = "void";
        CParam object;
        object.name = "object";
        object.type.base = "void";
        object.type.pointers = 1;
        destroy.params.push_back(std::move(object));
        result.functions.functions.push_back(std::move(destroy));
    }

    CFunctionDecl error;
    error.name = errorFunction;
    error.symbol = errorFunction;
    error.returnType.base = "char";
    error.returnType.pointers = 1;
    result.functions.functions.push_back(std::move(error));

    std::vector<CFunctionDecl> rest;   // what was not wrapped keeps the direct binding
    for (std::size_t i = 0; i < parsed.functions.size(); ++i)
        if (!wrappedIndices.count(i) && !parsed.functions[i].dropped) rest.push_back(parsed.functions[i]);

    result.library = library.generic_string();
    parsed.functions = std::move(rest);
    return result;
}

} // namespace extern_support
} // namespace Omogiscript
