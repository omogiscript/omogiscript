#pragma once
#include <unordered_map>
#include <vector>
#include <llvm/IR/DerivedTypes.h>
#include <llvm/IR/IRBuilder.h>

// A union's LLVM type is one block of storage. The member types live here, and these helpers stand in for
// getNumElements / getElementType / CreateStructGEP wherever a member is accessed by index.
namespace Omogiscript {

inline std::unordered_map<llvm::StructType*, std::vector<llvm::Type*>>& unionMembers() {
    static std::unordered_map<llvm::StructType*, std::vector<llvm::Type*>> members;
    return members;
}
inline unsigned memberCount(llvm::StructType* st) {
    auto it = unionMembers().find(st);
    return it == unionMembers().end() ? st->getNumElements() : static_cast<unsigned>(it->second.size());
}
inline llvm::Type* memberType(llvm::StructType* st, unsigned i) {
    auto it = unionMembers().find(st);
    return it == unionMembers().end() ? st->getElementType(i) : it->second[i];
}
inline llvm::Value* memberPointer(llvm::IRBuilderBase& b, llvm::StructType* st, llvm::Value* base, unsigned i,
                                  const llvm::Twine& name = "") {
    return unionMembers().count(st) ? base : b.CreateStructGEP(st, base, i, name);   // every member is at 0
}

} // namespace Omogiscript
