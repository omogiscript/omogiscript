// "oms update", and a "update available" notice. Only release packages (which carry
// version.json) do anything here. Set OMS_NO_UPDATE_CHECK=1 to turn the notice off.
#pragma once
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#ifdef _WIN32
#include <io.h>
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace OmsUpdate {
namespace fs = std::filesystem;

inline fs::path installDir() {
#ifdef _WIN32
    wchar_t buf[32768];
    DWORD n = GetModuleFileNameW(nullptr, buf, 32768);
    return n > 0 && n < 32768 ? fs::path(buf).parent_path() : fs::path();
#else
    std::error_code ec;
    return fs::read_symlink("/proc/self/exe", ec).parent_path();
#endif
}

// Runs oms-update from the install folder. With wait, returns its exit code.
inline int updater(const fs::path& dir, const std::string& arg, bool wait) {
#ifdef _WIN32
    const fs::path exe = dir / "oms-update.exe";
    std::wstring cmd = L"\"" + exe.wstring() + L"\" " + std::wstring(arg.begin(), arg.end());
    STARTUPINFOW si{};
    si.cb = sizeof si;
    PROCESS_INFORMATION pi{};
    if (!CreateProcessW(exe.c_str(), cmd.data(), nullptr, nullptr, FALSE, wait ? 0 : CREATE_NO_WINDOW,
                        nullptr, nullptr, &si, &pi)) return 1;
    DWORD code = 0;
    if (wait) {
        WaitForSingleObject(pi.hProcess, INFINITE);
        GetExitCodeProcess(pi.hProcess, &code);
    }
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return static_cast<int>(code);
#else
    std::string path = "'";
    for (char c : (dir / "oms-update").string()) path += c == '\'' ? std::string("'\\''") : std::string(1, c);
    const std::string cmd = path + "' " + arg + (wait ? "" : " >/dev/null 2>&1 &");
    return std::system(cmd.c_str()) == 0 ? 0 : 1;
#endif
}

// args holds only the words main() has already checked
inline int update(const std::string& args) {
    const fs::path dir = installDir();
    std::error_code ec;
    if (!fs::exists(dir / "version.json", ec)) {
        std::cerr << "This oms was not installed from a release, so it cannot update itself.\n";
        return 1;
    }
    return updater(dir, args, true);
}

// Yellow on a terminal, plain when NO_COLOR is set or the console has no ANSI support
inline void printNotice(const std::string& line) {
    const char* noColor = std::getenv("NO_COLOR");
    bool color = !noColor || !*noColor;
#ifdef _WIN32
    const HANDLE err = GetStdHandle(STD_ERROR_HANDLE);
    DWORD mode = 0;
    color = color && GetConsoleMode(err, &mode) && SetConsoleMode(err, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
#endif
    const std::string text = line + "  (run: oms update)";
    std::cerr << (color ? "\033[1;33m" + text + "\033[0m" : text) << "\n";
}

// Prints what the last background check found, and starts a new one if that is over 6 hours old.
// Never waits on the network, and stays quiet when stderr is not a terminal (CI, editors, pipes).
inline void notify() {
#ifdef _WIN32
    if (!_isatty(_fileno(stderr))) return;
#else
    if (!isatty(STDERR_FILENO)) return;
#endif
    if (std::getenv("OMS_NO_UPDATE_CHECK")) return;
    const fs::path dir = installDir();
    std::error_code ec;
    if (!fs::exists(dir / "version.json", ec)) return;

    std::string line;
    std::ifstream notice(dir / ".update-notice");
    if (std::getline(notice, line) && line.find("Update available") != std::string::npos)
        printNotice(line);

    const fs::path stamp = dir / ".update-stamp";
    const auto last = fs::last_write_time(stamp, ec);
    if (!ec && fs::file_time_type::clock::now() - last < std::chrono::hours(6)) return;
    if (!std::ofstream(stamp, std::ios::trunc)) return;   // read-only install: do not check every run
    updater(dir, "--notice", false);
}
} // namespace OmsUpdate
