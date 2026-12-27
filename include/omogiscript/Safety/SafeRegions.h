// include\omogiscript\SafeRegions.h
#pragma once
// Source regions written inside `safe { ... }` or `safe function ...`. The parser records one region per
// `safe` construct; later passes ask whether a span lies inside one (narrowing becomes an error there).
// Keyed by file path + start/end position, so nothing has to be added to Statement or to express().

#include <omogiscript/omogiscript_pch.h>
#include <omogiscript/Statements/Statement.h>
#include <string>
#include <unordered_map>
#include <vector>

namespace Omogiscript {
namespace SafeRegions {

struct Region {
    std::string filePath;
    size_t startLine = 0, startCol = 0, endLine = 0, endCol = 0;
};

inline std::vector<Region>& all() {
    static std::vector<Region> regions;
    return regions;
}

// Records the region from `startTok`-style start to end (inclusive of the last token's start column).
inline void add(const std::string& filePath, size_t startLine, size_t startCol, size_t endLine, size_t endCol) {
    for (const auto& r : all()) {
        if (r.filePath == filePath && r.startLine == startLine && r.startCol == startCol &&
            r.endLine == endLine && r.endCol == endCol) return;   // the formatter / LSP re-parse the same text
    }
    all().push_back({filePath, startLine, startCol, endLine, endCol});
}

// --safety-check: warn about likely mistakes in all of the user's code. It never turns on the `safe` bans.
inline bool& checkEverything() {
    static bool on = false;
    return on;
}

inline bool isStandardLibrary(std::string path) {
    for (char& c : path) if (c == '\\') c = '/';
    return path.find("standard/1/") != std::string::npos;
}

// True when the START of `span` lies inside a recorded region of the same file.
inline bool contains(const FileSpan& span) {
    if (!span.hasPosition()) return false;
    const size_t line = span.start.line, col = span.start.col;
    for (const auto& r : all()) {
        if (!r.filePath.empty() && !span.start.filePath.empty() && r.filePath != span.start.filePath) continue;
        if (line < r.startLine || (line == r.startLine && col < r.startCol)) continue;
        if (line > r.endLine || (line == r.endLine && col > r.endCol)) continue;
        return true;
    }
    return false;
}

// --checks=all: the runtime checks of `safe` (divide, array bounds, null) apply to all of the user's code.
inline bool& checkAllAtRuntime() {
    static bool on = false;
    return on;
}

inline bool runtimeChecks(const FileSpan& span) {
    return contains(span) || (checkAllAtRuntime() && span.hasPosition() && !isStandardLibrary(span.start.filePath));
}

// --no-bounds-warnings turns off the "might be out of bounds" guesses.
inline bool& boundsGuesses() {
    static bool on = true;
    return on;
}

// True when --safety-check should look at this span (the standard library is skipped).
inline bool linting(const FileSpan& span) {
    return checkEverything() && span.hasPosition() && !isStandardLibrary(span.start.filePath);
}

// The scope of the function whose body is being compiled, so `return &x` can tell a local from a global.
inline const void*& functionScope() {
    static const void* scope = nullptr;
    return scope;
}

struct EnterFunction {
    const void* outer = functionScope();
    explicit EnterFunction(const void* scope) { functionScope() = scope; }
    ~EnterFunction() { functionScope() = outer; }
};

// A statement `match`, recorded by the parser under the name of its hidden temp, for the exhaustiveness check.
struct MatchInfo {
    FileSpan span;
    bool hasDefault = false;
    std::vector<std::string> patterns;   // source text of each non-range pattern, e.g. "Color.Red"
};

inline std::unordered_map<std::string, MatchInfo>& matches() {
    static std::unordered_map<std::string, MatchInfo> table;
    return table;
}

inline void registerMatch(const std::string& tempName, const MatchInfo& info) {
    matches()[tempName] = info;
}

inline const MatchInfo* findMatch(const std::string& tempName) {
    auto it = matches().find(tempName);
    return it == matches().end() ? nullptr : &it->second;
}

} // namespace SafeRegions
} // namespace Omogiscript