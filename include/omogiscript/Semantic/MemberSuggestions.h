#pragma once
#include <algorithm>
#include <string>
#include <vector>

namespace Omogiscript {

// " Did you mean 'len'?" for a member that does not exist, or "" when nothing is close. `members` are the names the
// type really has (fields and methods).
inline std::string didYouMean(const std::string& wanted, const std::vector<std::string>& members) {
    auto has = [&](const std::string& n) { return std::find(members.begin(), members.end(), n) != members.end(); };

    // Names people bring from other languages, which spelling distance would not find.
    static const std::vector<std::vector<std::string>> synonyms = {
        {"len", "length", "size", "count"},
        {"push", "push_back", "append", "add"},
        {"at", "get"},
    };
    for (const auto& group : synonyms) {
        if (std::find(group.begin(), group.end(), wanted) == group.end()) continue;
        for (const auto& name : group)
            if (name != wanted && has(name)) return " Did you mean '" + name + "'?";
    }

    std::string best;
    size_t bestDistance = std::max<size_t>(1, wanted.size() / 3) + 1;
    for (const auto& name : members) {
        std::vector<size_t> prev(name.size() + 1), cur(name.size() + 1);
        for (size_t j = 0; j <= name.size(); ++j) prev[j] = j;
        for (size_t i = 1; i <= wanted.size(); ++i) {
            cur[0] = i;
            for (size_t j = 1; j <= name.size(); ++j)
                cur[j] = std::min({prev[j] + 1, cur[j - 1] + 1, prev[j - 1] + (wanted[i - 1] != name[j - 1])});
            std::swap(prev, cur);
        }
        if (name != wanted && prev[name.size()] < bestDistance) { bestDistance = prev[name.size()]; best = name; }
    }
    return best.empty() ? best : " Did you mean '" + best + "'?";
}

} // namespace Omogiscript
