// `oms lib add <name>...`: native C and C++ libraries through vcpkg, separate from `oms pkg`.

#include <omogiscript/Modules/PkgCli.h>
#include <nlohmann/json.hpp>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

namespace Omogiscript {
namespace {

namespace fs = std::filesystem;

// Dynamic triplets: the engine loads shared libraries.
std::string triplet() {
#if defined(_M_ARM64) || defined(__aarch64__)
    const std::string arch = "arm64";
#else
    const std::string arch = "x64";
#endif
#ifdef _WIN32
    return arch + "-mingw-dynamic";
#elif defined(__APPLE__)
    return arch + "-osx-dynamic";
#else
    return arch + "-linux-dynamic";
#endif
}

// Adds the name to "nativeLibs" by editing the text, so comments survive.
bool record(const std::string& name) {
    const fs::path file = "omogi.json";
    std::ifstream in(file, std::ios::binary);
    if (!in) return false;
    std::ostringstream buffer;
    buffer << in.rdbuf();
    std::string text = buffer.str();
    in.close();

    auto json = nlohmann::json::parse(text, nullptr, false, true);
    if (!json.is_object()) return false;
    const bool present = json.contains("nativeLibs");
    if (present) {
        if (!json["nativeLibs"].is_array()) return false;
        for (const auto& lib : json["nativeLibs"]) if (lib == name) return true;
        const size_t key = text.find("\"nativeLibs\"");
        const size_t open = key == std::string::npos ? key : text.find('[', key);
        if (open == std::string::npos) return false;
        text.insert(open + 1, "\"" + name + "\"" + (json["nativeLibs"].empty() ? "" : ", "));
    } else {
        const bool empty = json.empty();
        json["nativeLibs"] = {name};
        // The first '{' may sit inside a leading comment; the check below catches that.
        const size_t open = text.find('{');
        text.insert(open + 1, "\n  \"nativeLibs\": [\"" + name + "\"]" + (empty ? "\n" : ","));
    }
    const auto result = nlohmann::json::parse(text, nullptr, false, true);
    if (!result.is_object() || !result.contains("nativeLibs")) return false;
    std::ofstream out(file, std::ios::binary | std::ios::trunc);
    out << text;
    return static_cast<bool>(out);
}

} // namespace

int runLibCli(int argc, char* argv[]) {
    if (argc < 4 || std::string(argv[2]) != "add") {
        std::cerr << "usage: oms lib add <name>...\n";
        return 2;
    }
    if (!fs::exists("omogi.json")) {
        std::cerr << "error: no omogi.json here (run `oms pkg init`)\n";
        return 1;
    }
    std::string vcpkg = "vcpkg";
    if (const char* root = std::getenv("VCPKG_ROOT")) vcpkg = (fs::path(root) / "vcpkg").string();

    for (int i = 3; i < argc; ++i) {
        const std::string name = argv[i];
        // The name goes into a shell command, so only vcpkg's own characters are allowed.
        if (name.empty() || name[0] == '-' ||
            name.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789-") != std::string::npos) {
            std::cerr << "error: not a vcpkg port name: " << name << "\n";
            return 2;
        }
        std::string command = "\"" + vcpkg + "\" install " + name + ":" + triplet() +
                              " --classic --x-install-root=vcpkg_installed";
#ifdef _WIN32
        command += " --host-triplet=" + triplet();
        command = "\"" + command + "\"";   // cmd.exe /c strips one outer quote pair
#endif
        if (std::system(command.c_str()) != 0) {
            std::cerr << "error: vcpkg failed. Is it installed, with VCPKG_ROOT set?\n";
            return 1;
        }
        if (!record(name)) {
            std::cerr << "error: installed " << name << " but could not record it in omogi.json\n";
            return 1;
        }
        std::cout << "added " << name << "\n";
    }
    return 0;
}

} // namespace Omogiscript
