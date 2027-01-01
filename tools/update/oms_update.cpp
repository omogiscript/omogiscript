// oms-update: brings the folder it sits in up to the newest release on its channel.
// The channel is "stable" (v1.2.3 releases) or "nightly", and follows the installed version.
//   oms-update            install the newest release
//   oms-update --channel stable|nightly    move to the other channel
//   oms-update --uninstall [--purge] [--yes]    remove the install (--purge: the build cache too)
//   oms-update --check    only say whether one is available
//   oms-update --notice   same, written to .update-notice for oms to show (used by oms)
// Uses the curl and tar that ship with Windows 10+ and every common Linux.
#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <regex>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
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
    if (std::system(cmd.c_str()) != 0)
        throw std::runtime_error(tool == "curl" ? "could not download from GitHub. Check your connection, or try again later"
                                                : tool + " failed");
}

static std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), {});
}

static std::string firstMatch(const std::string& text, const std::string& pattern) {
    std::smatch m;
    return std::regex_search(text, m, std::regex(pattern)) ? m[1].str() : std::string();
}

// GitHub does not list releases newest first, so compare publish times
static std::string newestTag(const std::string& json, const std::string& pattern) {
    const std::regex tag("^\"tag_name\"\\s*:\\s*\"" + pattern + "\"");
    const std::regex published("^\"published_at\"\\s*:\\s*\"([0-9TZ:-]+)\"");
    std::string best, bestTime;
    for (std::size_t at = json.find("\"tag_name\""); at != std::string::npos; at = json.find("\"tag_name\"", at + 1)) {
        std::smatch t, p;
        const std::string head = json.substr(at, 200);
        if (!std::regex_search(head, t, tag)) continue;
        const std::size_t when = json.find("\"published_at\"", at);
        if (when == std::string::npos) continue;
        const std::string tail = json.substr(when, 100);
        if (std::regex_search(tail, p, published) && p[1].str() > bestTime) {   // ISO times sort as text
            bestTime = p[1].str();
            best = t[1].str();
        }
    }
    return best;
}

// The releases feed, for when the API refuses (it limits anonymous requests). Same rule: newest publish time wins.
static std::string newestInFeed(const std::string& feed, const std::string& pattern) {
    const std::regex link("/releases/tag/" + pattern + "\"");
    const std::regex updated("<updated>([0-9TZ:+-]+)</updated>");
    std::string best, bestTime;
    for (std::size_t at = feed.find("<entry>"); at != std::string::npos; at = feed.find("<entry>", at + 1)) {
        const std::string entry = feed.substr(at, feed.find("</entry>", at) - at);
        std::smatch t, u;
        if (std::regex_search(entry, t, link) && std::regex_search(entry, u, updated) && u[1].str() > bestTime) {
            bestTime = u[1].str();
            best = t[1].str();
        }
    }
    return best;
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

// files.txt lists what a release put here. Updating and uninstalling touch nothing else.
static std::vector<fs::path> manifest(const fs::path& dir) {
    std::vector<fs::path> files;
    std::ifstream in(dir / "files.txt");
    for (std::string line; std::getline(in, line);) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        const fs::path rel = fs::u8path(line);
        bool inside = !rel.empty() && !rel.has_root_path();
        for (const auto& part : rel) inside = inside && part != "..";
        if (inside) files.push_back(rel);
    }
    return files;
}

// Leftovers of renamed running files, for listed files only
static void removeOldFiles(const fs::path& dir) {
    for (const auto& rel : manifest(dir)) {
        fs::path old = dir / rel;
        old += ".old";
        std::error_code ec;
        fs::remove(old, ec);
    }
}

// Removes the folders a file sat in, for as long as they are empty
static void pruneParents(const fs::path& dir, const fs::path& rel) {
    for (fs::path p = rel.parent_path(); !p.empty(); p = p.parent_path()) {
        std::error_code ec;
        if (!fs::is_empty(dir / p, ec) || ec || !fs::remove(dir / p, ec)) return;
    }
}

static fs::path cacheDir() {
    auto env = [](const char* name) { const char* v = std::getenv(name); return std::string(v ? v : ""); };
#ifdef _WIN32
    if (const auto p = env("LOCALAPPDATA"); !p.empty()) return fs::path(p) / "omogiscript" / "cache";
#else
    if (const auto p = env("XDG_CACHE_HOME"); !p.empty()) return fs::path(p) / "omogiscript";
    if (const auto p = env("HOME"); !p.empty()) return fs::path(p) / ".cache" / "omogiscript";
#endif
    return {};
}

#ifdef _WIN32
// Takes the install folder out of the user's PATH, leaving every other entry as it was
static void removeFromUserPath(const fs::path& dir) {
    HKEY key;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Environment", 0, KEY_READ | KEY_WRITE, &key) != ERROR_SUCCESS) return;
    DWORD type = 0, size = 0;
    if (RegQueryValueExW(key, L"Path", nullptr, &type, nullptr, &size) == ERROR_SUCCESS && size) {
        std::wstring value(size / sizeof(wchar_t), L'\0');
        RegQueryValueExW(key, L"Path", nullptr, &type, reinterpret_cast<BYTE*>(value.data()), &size);
        value.resize(wcslen(value.c_str()));
        std::wstringstream in(value);
        std::wstring kept;
        bool found = false;
        for (std::wstring item; std::getline(in, item, L';');) {
            std::wstring trimmed = item;
            while (!trimmed.empty() && trimmed.back() == L'\\') trimmed.pop_back();
            if (_wcsicmp(trimmed.c_str(), dir.wstring().c_str()) == 0) { found = true; continue; }
            if (!item.empty()) kept += (kept.empty() ? L"" : L";") + item;
        }
        if (found) {
            RegSetValueExW(key, L"Path", 0, type, reinterpret_cast<const BYTE*>(kept.c_str()),
                           static_cast<DWORD>((kept.size() + 1) * sizeof(wchar_t)));
            std::cout << "Removed it from your PATH (open a new terminal to see that)\n";
        }
    }
    RegCloseKey(key);
}

static std::string batchQuoted(const fs::path& p) {
    std::string out = "\"";
    for (char c : p.u8string()) out += c == '%' ? std::string("%%") : std::string(1, c);
    return out + "\"";
}

// Running files cannot be deleted: a small script retries after this process and oms have exited
static void deleteLater(const fs::path& dir, const std::vector<fs::path>& locked) {
    const fs::path script = fs::temp_directory_path() / ("oms-uninstall-" + std::to_string(GetCurrentProcessId()) + ".cmd");
    std::ofstream out(script);
    out << "@echo off\nchcp 65001 >nul\n";
    for (std::size_t i = 0; i < locked.size(); ++i) {
        const std::string file = batchQuoted(dir / locked[i]);
        out << "set n=0\n:r" << i << "\ndel /f /q " << file << " >nul 2>&1\nif not exist " << file << " goto d" << i
            << "\nset /a n+=1\nif %n% geq 30 goto d" << i << "\nping -n 2 127.0.0.1 >nul\ngoto r" << i << "\n:d" << i << "\n";
    }
    for (const auto& rel : locked)
        for (fs::path p = rel.parent_path(); !p.empty(); p = p.parent_path())
            out << "rmdir " << batchQuoted(dir / p) << " >nul 2>&1\n";
    out << "rmdir " << batchQuoted(dir) << " >nul 2>&1\ndel \"%~f0\"\n";
    out.close();
    std::wstring cmd = L"cmd.exe /d /c \"\"" + script.wstring() + L"\"\"";
    STARTUPINFOW si{};
    si.cb = sizeof si;
    PROCESS_INFORMATION pi{};
    const std::wstring temp = fs::temp_directory_path().wstring();
    if (!CreateProcessW(nullptr, cmd.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, temp.c_str(), &si, &pi))
        throw std::runtime_error("could not start the cleanup script");
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
}
#endif

// Undoes what the one-command installers add outside the install folder
static void removeInstallerExtras(const fs::path& dir) {
#ifdef _WIN32
    HKEY key;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Environment", 0, KEY_READ | KEY_WRITE, &key) != ERROR_SUCCESS) return;
    wchar_t value[32768] = {};
    DWORD size = sizeof(value) - sizeof(wchar_t);
    if (RegQueryValueExW(key, L"OMOGISCRIPT_ROOT", nullptr, nullptr, reinterpret_cast<BYTE*>(value), &size) == ERROR_SUCCESS
        && _wcsicmp(value, dir.wstring().c_str()) == 0)
        RegDeleteValueW(key, L"OMOGISCRIPT_ROOT");
    RegCloseKey(key);
#else
    const char* home = std::getenv("HOME");
    if (!home || !*home) return;
    std::error_code ec;
    // The launcher, only if it points at this install
    const fs::path launcher = fs::path(home) / ".local" / "bin" / "oms";
    if (fs::is_regular_file(launcher, ec)) {
        std::ifstream in(launcher);
        const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        if (text.find('"' + dir.string() + "/oms\"") != std::string::npos) fs::remove(launcher, ec);
    }
    // The PATH lines the installer marked
    for (const char* name : {".bashrc", ".zshrc"}) {
        const fs::path rc = fs::path(home) / name;
        std::ifstream in(rc);
        std::string kept, line;
        bool found = false;
        while (std::getline(in, line)) {
            if (line.find("# added by OmogiScript") != std::string::npos) found = true;
            else kept += line + "\n";
        }
        in.close();
        if (found) std::ofstream(rc) << kept;
    }
#endif
}

static void uninstall(const fs::path& dir, bool purge, bool yes) {
#ifdef _WIN32
    if (fs::exists(dir / "unins000.exe"))
        throw std::runtime_error("this copy came from the installer: remove it under Settings > Apps > Installed apps");
#else
    const std::string where = dir.string();
    if (where.rfind("/usr/", 0) == 0 && where.rfind("/usr/local/", 0) != 0)
        throw std::runtime_error("this copy came from a system package: remove it with your package manager");
#endif
    std::vector<fs::path> files = manifest(dir);
    if (files.empty()) throw std::runtime_error("files.txt is missing, so nothing was removed. Update first, or delete the folder by hand");

    const fs::path cache = cacheDir();
    std::cout << "This removes the " << files.size() << " files OmogiScript installed in " << dir.string() << "\n";
    if (purge && !cache.empty()) std::cout << "and the build cache in " << cache.string() << "\n";
#ifdef _WIN32
    const fs::path sdk = cache.empty() ? fs::path() : cache.parent_path() / "android-sdk";
    if (purge && !sdk.empty() && fs::exists(sdk)) std::cout << "and the Android SDK in " << sdk.string() << "\n";
#endif
    std::cout << "Your own files and projects are kept.\n";
    if (!yes) {
        std::cout << "Continue? [y/N] " << std::flush;
        std::string answer;
        std::getline(std::cin, answer);
        if (answer != "y" && answer != "Y") { std::cout << "Nothing was removed\n"; return; }
    }

    for (const char* extra : {".update-notice", ".update-stamp"}) files.push_back(extra);
    std::vector<fs::path> locked;
    for (const auto& rel : files) {
        std::error_code ec;
        fs::remove(dir / rel, ec);
        if (ec) locked.push_back(rel);
        else pruneParents(dir, rel);
    }
    std::error_code ec;
    if (purge && !cache.empty()) fs::remove_all(cache, ec);
    removeInstallerExtras(dir);
#ifdef _WIN32
    removeFromUserPath(dir);
    if (purge && !sdk.empty()) {
        fs::remove_all(sdk, ec);
        fs::remove(cache.parent_path(), ec);   // only succeeds if now empty
    }
    if (!locked.empty()) deleteLater(dir, locked);
#else
    for (const auto& rel : locked) std::cerr << "Could not remove " << (dir / rel).string() << "\n";
    if (!locked.empty()) throw std::runtime_error("some files are left (permissions?)");
#endif
    if (fs::is_empty(dir, ec) && !ec) fs::remove(dir, ec);
    std::cout << "OmogiScript was uninstalled\n";
}

static void update(const fs::path& dir, const fs::path& work, bool check, bool notice, std::string channel) {
    const std::string current = firstMatch(readFile(dir / "version.json"), "\"tag\"\\s*:\\s*\"([^\"]+)\"");
    if (current.empty()) throw std::runtime_error("version.json is missing: this is not a release install");

    if (channel.empty()) channel = current.rfind("nightly-", 0) == 0 ? "nightly" : "stable";
    const bool stable = channel == "stable";

    // /releases/latest is the newest full release; nightlies are prereleases, found in the list
    const std::string api = "https://api.github.com/repos/" + kRepo + "/releases";
    const std::string pattern = stable ? "(v[0-9]+\\.[0-9]+\\.[0-9]+)" : "(nightly-[0-9a-f-]+)";
    std::string latest;
    try {
        // no -S: a refusal here is not an error yet
        run(work, "curl", "-fsL -o releases.json \"" + api + (stable ? "/latest" : "?per_page=30") + "\"");
        latest = newestTag(readFile(work / "releases.json"), pattern);
    } catch (const std::runtime_error&) {
        run(work, "curl", "-fsSL -o releases.atom https://github.com/" + kRepo + "/releases.atom");
        latest = newestInFeed(readFile(work / "releases.atom"), pattern);
    }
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

    const std::vector<fs::path> before = manifest(dir);
    for (const auto& e : fs::recursive_directory_iterator(root)) {
        const fs::path rel = fs::relative(e.path(), root);
        if (!e.is_directory() && rel != "version.json") install(e.path(), dir / rel);
    }
    install(root / "version.json", dir / "version.json");   // last: a failed update is retried
    // Files the old release had and the new one does not
    const std::vector<fs::path> after = manifest(dir);
    if (!after.empty())
        for (const auto& rel : before)
            if (std::find(after.begin(), after.end(), rel) == after.end()) {
                std::error_code ec;
                fs::remove(dir / rel, ec);
                if (!ec) pruneParents(dir, rel);
            }
    fs::remove(dir / ".update-notice");
    std::cout << "Updated to " << latest << "\n";
}

int main(int argc, char** argv) {
    bool check = false, notice = false, remove = false, purge = false, yes = false;
    std::string channel;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        const std::string next = i + 1 < argc ? argv[i + 1] : "";
        if (arg == "--check") check = true;
        else if (arg == "--notice") notice = true;
        else if (arg == "--uninstall") remove = true;
        else if (arg == "--purge") purge = true;
        else if (arg == "--yes") yes = true;
        else if (arg == "--channel" && (next == "stable" || next == "nightly")) channel = argv[++i];
        else {
            std::cerr << "usage: oms-update [--check] [--channel stable|nightly] | --uninstall [--purge] [--yes]\n";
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
        if (remove) uninstall(dir, purge, yes);
        else update(dir, work, check, notice, channel);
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
