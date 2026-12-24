// oms-update: brings the folder it sits in up to the newest release on its channel.
// The channel is "stable" (v1.2.3 releases) or "nightly", and follows the installed version.
//   oms-update            install the newest release
//   oms-update --channel stable|nightly    move to the other channel
//   oms-update --check    only say whether one is available
//   oms-update --notice   same, written to .update-notice for oms to show (used by oms)
// Uses the curl and tar that ship with Windows 10+ and every common Linux.
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <regex>
#include <sstream>
#include <stdexcept>
#include <string>
#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace fs = std::filesystem;
static const std::string kRepo = "omogiscript/omogiscript";

static fs::path installDir() {
#ifdef _WIN32
    wchar_t buf[32768];
    const DWORD n = GetModuleFileNameW(nullptr, buf, 32768);
    if (!n || n >= 32768) throw std::runtime_error("cannot find my own folder");
    return fs::path(buf).parent_path();
#else
    return fs::read_symlink("/proc/self/exe").parent_path();
#endif
}

// Runs a system tool inside `work`, so no path with spaces has to be quoted
static void run(const fs::path& work, const std::string& tool, const std::string& args) {
    fs::current_path(work);
#ifdef _WIN32
    char sys[MAX_PATH];
    GetSystemDirectoryA(sys, MAX_PATH);
    const std::string cmd = std::string(sys) + "\\" + tool + ".exe " + args;
#else
    const std::string cmd = tool + " " + args;
#endif
    if (std::system(cmd.c_str()) != 0) throw std::runtime_error(tool + " failed");
}

static std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), {});
}

static std::string firstMatch(const std::string& text, const std::string& pattern) {
    std::smatch m;
    return std::regex_search(text, m, std::regex(pattern)) ? m[1].str() : std::string();
}

static void verify(const fs::path& work, const std::string& file, const std::string& expected) {
#ifdef _WIN32
    run(work, "certutil", "-hashfile " + file + " SHA256 > hash.txt");
    const std::string actual = firstMatch(readFile(work / "hash.txt"), "\\n([0-9a-fA-F]{64})");
#else
    run(work, "sha256sum", file + " > hash.txt");
    const std::string actual = firstMatch(readFile(work / "hash.txt"), "^([0-9a-f]{64})");
#endif
    if (actual != expected) throw std::runtime_error("checksum mismatch, nothing was changed");
}

// A running exe or loaded DLL cannot be overwritten on Windows, but it can be renamed
static void install(const fs::path& from, const fs::path& to) {
    fs::create_directories(to.parent_path());
    if (fs::exists(to)) {
        fs::path old = to;
        old += ".old";
        std::error_code ec;
        fs::remove(old, ec);
        fs::rename(to, old);
    }
    fs::copy_file(from, to);
}

static void removeOldFiles(const fs::path& dir) {
    std::error_code ec;
    for (auto it = fs::recursive_directory_iterator(dir, ec); !ec && it != fs::end(it); it.increment(ec))
        if (it->path().extension() == ".old") { std::error_code skip; fs::remove(it->path(), skip); }
}

static void update(const fs::path& dir, const fs::path& work, bool check, bool notice, std::string channel) {
    const std::string current = firstMatch(readFile(dir / "version.json"), "\"tag\"\\s*:\\s*\"([^\"]+)\"");
    if (current.empty()) throw std::runtime_error("version.json is missing: this is not a release install");

    if (channel.empty()) channel = current.rfind("nightly-", 0) == 0 ? "nightly" : "stable";
    const bool stable = channel == "stable";

    // /releases/latest is the newest full release; nightlies are prereleases, found in the list
    const std::string api = "https://api.github.com/repos/" + kRepo + "/releases";
    run(work, "curl", "-fsSL -o releases.json \"" + api + (stable ? "/latest" : "?per_page=30") + "\"");
    const std::string pattern = stable ? "(v[0-9]+\\.[0-9]+\\.[0-9]+)" : "(nightly-[0-9a-f-]+)";
    const std::string latest = firstMatch(readFile(work / "releases.json"),
                                          "\"tag_name\"\\s*:\\s*\"" + pattern + "\"");
    if (latest.empty()) throw std::runtime_error("no " + channel + " release found");

    const std::string message = latest == current ? "" : "Update available: " + current + " -> " + latest;
    if (notice) { std::ofstream(dir / ".update-notice") << message << "\n"; return; }
    if (message.empty()) { std::cout << "Up to date (" << current << ")\n"; return; }
    std::cout << message << "\n";
    if (check) return;

    const std::string url = "https://github.com/" + kRepo + "/releases/download/" + latest + "/";
    run(work, "curl", "-fsSL -o sums.txt " + url + "SHA256SUMS.txt");
#ifdef _WIN32
    const std::string suffix = "-windows-x64\\.zip";
#else
    const std::string suffix = "-linux-x86_64\\.tar\\.gz";
#endif
    const std::string sums = readFile(work / "sums.txt");
    const std::string name = firstMatch(sums, "[ *](omogiscript-[A-Za-z0-9.-]+" + suffix + ")");
    const std::string hash = firstMatch(sums, "([0-9a-f]{64}) [ *]omogiscript-[A-Za-z0-9.-]+" + suffix);
    if (name.empty() || hash.empty()) throw std::runtime_error("this release has no build for this system");

    run(work, "curl", "-fL --progress-bar -o " + name + " " + url + name);
    verify(work, name, hash);
    fs::create_directory(work / "new");
    run(work, "tar", "-xf " + name + " -C new");
    fs::path root = work / "new";
#ifndef _WIN32
    root /= name.substr(0, name.size() - std::string(".tar.gz").size());
#endif

    for (const auto& e : fs::recursive_directory_iterator(root)) {
        const fs::path rel = fs::relative(e.path(), root);
        if (!e.is_directory() && rel != "version.json") install(e.path(), dir / rel);
    }
    install(root / "version.json", dir / "version.json");   // last: a failed update is retried
    fs::remove(dir / ".update-notice");
    std::cout << "Updated to " << latest << "\n";
}

int main(int argc, char** argv) {
    bool check = false, notice = false;
    std::string channel;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        const std::string next = i + 1 < argc ? argv[i + 1] : "";
        if (arg == "--check") check = true;
        else if (arg == "--notice") notice = true;
        else if (arg == "--channel" && (next == "stable" || next == "nightly")) channel = argv[++i];
        else {
            std::cerr << "usage: oms-update [--check] [--channel stable|nightly]\n";
            return 2;
        }
    }
    fs::path work;
    int code = 0;
    try {
        const fs::path dir = installDir();
        removeOldFiles(dir);
#ifdef _WIN32
        const auto id = GetCurrentProcessId();
#else
        const auto id = getpid();
#endif
        work = fs::temp_directory_path() / ("oms-update-" + std::to_string(id));
        fs::create_directories(work);
        update(dir, work, check, notice, channel);
    } catch (const std::exception& e) {
        std::cerr << "oms-update: " << e.what() << "\n";
        code = 1;
    }
    std::error_code ec;
    if (!work.empty()) {
        fs::current_path(fs::temp_directory_path(ec), ec);
        fs::remove_all(work, ec);
    }
    return code;
}
