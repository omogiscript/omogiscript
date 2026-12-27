#pragma once

#include <llvm/IR/Module.h>
#include <llvm/IR/ValueHandle.h>
#include <string>
#include <unordered_map>
#include <vector>

namespace Omogiscript {

// Finds functions named "<Struct>.destructor..." or "<Struct>.constructor..." without scanning the whole module.
// The index catches up lazily: LLVM appends new functions to the end of the module, so each lookup only reads
// the ones added since the last lookup. Handles go null when a function is erased.
class FunctionNameIndex {
public:
    // First function, in module order, whose name starts with `prefix` and satisfies `accept`.
    // `prefix` must end in ".destructor" or ".constructor".
    template <typename Accept>
    llvm::Function* find(llvm::Module& mod, const std::string& prefix, Accept accept) {
        Entry& entry = entries_[&mod];
        update(mod, entry);
        const auto found = entry.byPrefix.find(prefix);
        if (found == entry.byPrefix.end()) return nullptr;
        for (const llvm::WeakVH& handle : found->second) {
            auto* f = llvm::cast_or_null<llvm::Function>(static_cast<llvm::Value*>(handle));
            if (f && f->getParent() == &mod && f->getName().starts_with(prefix) && accept(*f)) return f;
        }
        return nullptr;
    }

private:
    struct Entry {
        llvm::WeakVH last;   // last function already indexed
        std::unordered_map<std::string, std::vector<llvm::WeakVH>> byPrefix;
    };

    static void update(llvm::Module& mod, Entry& entry) {
        auto* last = llvm::cast_or_null<llvm::Function>(static_cast<llvm::Value*>(entry.last));
        llvm::Module::iterator it;
        if (last && last->getParent() == &mod) {
            it = std::next(last->getIterator());
        } else {   // first use, or the last indexed function was erased: start again
            entry.byPrefix.clear();
            it = mod.begin();
        }
        for (; it != mod.end(); ++it) {
            const llvm::StringRef name = it->getName();
            for (const llvm::StringRef kind : {".destructor", ".constructor"}) {
                const size_t at = name.find(kind);
                if (at != llvm::StringRef::npos)
                    entry.byPrefix[name.substr(0, at + kind.size()).str()].emplace_back(&*it);
            }
            entry.last = &*it;
        }
    }

    std::unordered_map<const llvm::Module*, Entry> entries_;
};

}  // namespace Omogiscript
