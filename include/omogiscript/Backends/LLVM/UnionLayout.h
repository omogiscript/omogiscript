#pragma once
#include <unordered_map>
#include <vector>
#include <llvm/IR/DerivedTypes.h>
#include <llvm/IR/IRBuilder.h>

// Unions and structs with bitfields: their LLVM type is one block of storage, and the members are described
// here. These helpers stand in for getNumElements / getElementType / CreateStructGEP.
namespace Omogiscript {

struct MemberLayout {
    llvm::Type* type = nullptr;
    uint64_t offset = 0;      // bytes from the start
    unsigned shift = 0;       // bitfields: first bit within the byte at `offset`
    unsigned width = 0;       // bitfields: number of bits; 0 for an ordinary member
    bool isSigned = false;
};

inline std::unordered_map<llvm::StructType*, std::vector<MemberLayout>>& customLayouts() {
    static std::unordered_map<llvm::StructType*, std::vector<MemberLayout>> layouts;
    return layouts;
}
inline unsigned memberCount(llvm::StructType* st) {
    auto it = customLayouts().find(st);
    return it == customLayouts().end() ? st->getNumElements() : static_cast<unsigned>(it->second.size());
}
inline llvm::Type* memberType(llvm::StructType* st, unsigned i) {
    auto it = customLayouts().find(st);
    return it == customLayouts().end() ? st->getElementType(i) : it->second[i].type;
}
inline const MemberLayout* bitMember(llvm::StructType* st, unsigned i) {
    auto it = customLayouts().find(st);
    return it == customLayouts().end() || !it->second[i].width ? nullptr : &it->second[i];
}
inline llvm::Value* memberPointer(llvm::IRBuilderBase& b, llvm::StructType* st, llvm::Value* base, unsigned i,
                                  const llvm::Twine& name = "") {
    auto it = customLayouts().find(st);
    if (it == customLayouts().end()) return b.CreateStructGEP(st, base, i, name);
    return it->second[i].offset ? b.CreateConstInBoundsGEP1_64(b.getInt8Ty(), base, it->second[i].offset, name) : base;
}

// `address` is memberPointer() of the bitfield; only the bytes it occupies are touched.
inline llvm::Value* loadBits(llvm::IRBuilderBase& b, const MemberLayout& m, llvm::Value* address, bool isVolatile) {
    llvm::Type* unit = b.getIntNTy((m.shift + m.width + 7) / 8 * 8);
    llvm::Value* v = b.CreateAlignedLoad(unit, address, llvm::Align(1), isVolatile);
    v = b.CreateTrunc(b.CreateLShr(v, m.shift), b.getIntNTy(m.width));
    return m.isSigned ? b.CreateSExtOrTrunc(v, m.type) : b.CreateZExtOrTrunc(v, m.type);
}
// Returns the value as it reads back (cut to the field's width).
inline llvm::Value* storeBits(llvm::IRBuilderBase& b, const MemberLayout& m, llvm::Value* address,
                              llvm::Value* value, bool isVolatile) {
    const unsigned bits = (m.shift + m.width + 7) / 8 * 8;
    llvm::Type* unit = b.getIntNTy(bits);
    llvm::Value* cut = b.CreateZExtOrTrunc(b.CreateZExtOrTrunc(value, b.getIntNTy(m.width)), unit);
    llvm::Value* old = b.CreateAlignedLoad(unit, address, llvm::Align(1), isVolatile);
    const llvm::APInt mask = llvm::APInt::getBitsSet(bits, m.shift, m.shift + m.width);
    llvm::Value* merged = b.CreateOr(b.CreateAnd(old, b.getInt(~mask)), b.CreateShl(cut, m.shift));
    b.CreateAlignedStore(merged, address, llvm::Align(1), isVolatile);
    llvm::Value* narrow = b.CreateZExtOrTrunc(value, b.getIntNTy(m.width));
    return m.isSigned ? b.CreateSExtOrTrunc(narrow, m.type) : b.CreateZExtOrTrunc(narrow, m.type);
}

} // namespace Omogiscript
