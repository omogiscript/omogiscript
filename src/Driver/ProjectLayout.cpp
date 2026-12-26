// src/Driver/ProjectLayout.cpp
#include <omogiscript/Driver/ProjectLayout.h>

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iterator>
#include <set>
#include <sstream>

namespace fs = std::filesystem;

namespace Omogiscript::ProjectLayout {

namespace {

constexpr const char* kHeader = "# --- Omogiscript build output and caches (oms pkg gitignore) ---";

std::string lower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

// "/bin-int/", "bin-int/" and "bin-int" are the same folder pattern. Comments and blank lines give "".
std::string normalizePattern(std::string line) {
    while (!line.empty() && (line.back() == '\r' || line.back() == ' ' || line.back() == '\t')) line.pop_back();
    size_t start = 0;
    while (start < line.size() && (line[start] == ' ' || line[start] == '\t')) ++start;
    line.erase(0, start);
    if (line.empty() || line[0] == '#' || line[0] == '!') return "";
    if (line[0] == '/') line.erase(0, 1);
    while (!line.empty() && line.back() == '/') line.pop_back();
    return line;
}

} // namespace

std::optional<fs::path> findProjectRoot(const fs::path& start) {
    std::error_code ec;
    fs::path dir = start.empty() ? fs::current_path(ec) : fs::absolute(start, ec).lexically_normal();
    if (ec) return std::nullopt;
    if (!fs::is_directory(dir, ec)) dir = dir.parent_path();   // a file, or a path that does not exist yet
    while (!dir.empty()) {
        if (fs::is_regular_file(dir / "omogi.json", ec)) return dir;
        const fs::path parent = dir.parent_path();
        if (parent == dir) break;
        dir = parent;
    }
    return std::nullopt;
}

std::string configName(bool debugInfo, int optimizationLevel) {
    return (debugInfo || optimizationLevel == 0) ? "Debug" : "Release";
}

std::string platformDir(const std::string& config, const std::string& os, const std::string& arch) {
    return config + "-" + lower(os) + "-" + lower(arch);
}

const std::vector<std::string>& recommendedIgnoreEntries() {
    static const std::vector<std::string> entries = {
        "bin/",             // finished builds: bin/<Config>-<os>-<arch>/ with the executable, APK and DLLs
        "bin-int/",         // temporary files: object files, Android staging
        "build/",           // older output folder (build/android/...)
        "esp/",             // --target uefi boot folder
        ".oscache/",        // build cache
        ".omogiscript/",    // debug logs
        ".omogi/",          // downloaded dependencies
        "omogi.json.bak",
        "*.log",
        "*.o",
        "*.obj",
        "*.pdb",
        "*.ilk",
        "*.apk",
        "*.idsig",
    };
    return entries;
}

GitIgnoreResult updateGitIgnore(const fs::path& dir, bool dryRun) {
    GitIgnoreResult result;
    const fs::path file = dir / ".gitignore";
    std::error_code ec;

    std::string content;
    const bool exists = fs::is_regular_file(file, ec);
    if (exists) {
        std::ifstream in(file, std::ios::binary);
        if (!in) { result.error = "cannot read " + file.string(); return result; }
        content.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    }
    result.created = !exists;

    std::set<std::string> have;
    std::istringstream lines(content);
    for (std::string line; std::getline(lines, line);) {
        const std::string p = normalizePattern(line);
        if (!p.empty()) have.insert(p);
    }
    for (const std::string& entry : recommendedIgnoreEntries())
        if (!have.count(normalizePattern(entry))) result.added.push_back(entry);

    result.ok = true;
    if (result.added.empty() || dryRun) return result;

    const std::string eol = content.find("\r\n") != std::string::npos ? "\r\n" : "\n";
    std::string out;
    if (!content.empty()) {
        if (content.back() != '\n') out += eol;
        out += eol;   // blank line before our block
    }
    if (content.find(kHeader) == std::string::npos) out += std::string(kHeader) + eol;
    for (const std::string& entry : result.added) out += entry + eol;

    fs::create_directories(dir, ec);
    std::ofstream w(file, std::ios::binary | std::ios::app);
    if (!w || !(w << out)) {
        result.ok = false;
        result.error = "cannot write " + file.string();
    }
    return result;
}

void ensureGitIgnore(const fs::path& dir) {
    std::error_code ec;
    if (fs::exists(dir / ".gitignore", ec)) return;
    updateGitIgnore(dir);
}

} // namespace Omogiscript::ProjectLayout
