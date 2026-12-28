#pragma once
#include <string>
#include <unordered_map>

namespace Omogiscript {

// Functions and variables that an imported C header declares but no library exports. Declaring one
// is harmless (headers routinely list more than their library has); only a use is an error. The
// "not found" diagnostics look the name up here to say why. Keys are the C name and the mangled name.
inline std::unordered_map<std::string, std::string> missingHeaderExterns;

// The reason `name` was skipped, or "" if it was not. Accepts a callee written with its "(...)".
inline std::string missingHeaderExternReason(const std::string& name) {
    auto it = missingHeaderExterns.find(name);
    if (it == missingHeaderExterns.end()) it = missingHeaderExterns.find(name.substr(0, name.find('(')));
    return it == missingHeaderExterns.end() ? std::string() : it->second;
}

} // namespace Omogiscript
