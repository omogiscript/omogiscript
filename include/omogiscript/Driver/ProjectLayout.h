// include/omogiscript/Driver/ProjectLayout.h
// Where a project's build output goes, and which files its .gitignore should hide.
//
//   <project>/bin/<Config>-<os>-<arch>/       the executable / APK and the DLLs copied next to it
//   <project>/bin-int/<Config>-<os>-<arch>/   temporary files: .o objects, Android staging, ...
//
// A "project" is a folder with an omogi.json (the same rule the build cache uses). A loose .oms file
// that is not inside a project keeps the old behaviour (output next to the source).
#pragma once
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace Omogiscript::ProjectLayout {

// Nearest folder at or above `start` that holds an omogi.json. `start` may be a file or a folder.
std::optional<std::filesystem::path> findProjectRoot(const std::filesystem::path& start);

// "Debug" for -g or -O 0, otherwise "Release".
std::string configName(bool debugInfo, int optimizationLevel);

// "Release-windows-x86_64": <Config>-<os>-<arch>, all lower case after the config.
std::string platformDir(const std::string& config, const std::string& os, const std::string& arch);

inline std::filesystem::path binDir(const std::filesystem::path& root, const std::string& platform) {
    return root / "bin" / platform;
}
inline std::filesystem::path objDir(const std::filesystem::path& root, const std::string& platform) {
    return root / "bin-int" / platform;
}

// The patterns every project's .gitignore should contain.
const std::vector<std::string>& recommendedIgnoreEntries();

struct GitIgnoreResult {
    bool ok = false;                  // false: the file could not be read or written (see error)
    bool created = false;             // the file did not exist
    std::vector<std::string> added;   // patterns that were missing and got appended
    std::string error;
};

// Makes sure `<dir>/.gitignore` ignores every recommendedIgnoreEntries() pattern. Creates the file if it is
// missing; otherwise appends only the patterns that are not already covered (`/bin-int`, `bin-int/` and
// `bin-int` all count as the same pattern) under a comment header and never touches the existing lines.
// dryRun reports what would be added without writing.
GitIgnoreResult updateGitIgnore(const std::filesystem::path& dir, bool dryRun = false);

// Creates `<dir>/.gitignore` with the recommended patterns only when there is no .gitignore yet.
void ensureGitIgnore(const std::filesystem::path& dir);

} // namespace Omogiscript::ProjectLayout
