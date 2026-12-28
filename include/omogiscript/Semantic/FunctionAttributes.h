#pragma once
// Place next to the other headers (e.g. include/omogiscript/FunctionAttributes.h).
//
// Function attributes written before `function` (`naked function f() { }`, `interrupt function isr(frame: void*) { }`)
// are recorded here by the parser, keyed by the declared function name, and applied by IRGenerator::registerFunction.
// This is a side table so no declaration/expression class had to change; it applies to every overload of that name.
#include <set>
#include <unordered_set>
#include <string>
#include <unordered_map>

namespace Omogiscript {

inline std::unordered_map<std::string, std::set<std::string>>& functionAttributeRegistry() {
    static std::unordered_map<std::string, std::set<std::string>> registry;
    return registry;
}

// `mangledName` may be "isr(Void_ptr)" or module-qualified "Mod.isr(...)": match the declared name.
inline std::set<std::string> functionAttributesFor(const std::string& mangledName) {
    const std::string base = mangledName.substr(0, mangledName.find('('));
    auto& registry = functionAttributeRegistry();
    auto it = registry.find(base);
    if (it == registry.end()) {
        const auto dot = base.rfind('.');
        if (dot != std::string::npos) it = registry.find(base.substr(dot + 1));
    }
    return it == registry.end() ? std::set<std::string>() : it->second;
}

// `packed struct Name { ... }`: names recorded by the parser, read when the LLVM struct type is created
// (IRGenerator::createStructType). Like function attributes this is a side table keyed by the declared name.
inline std::unordered_set<std::string>& packedStructRegistry() {
    static std::unordered_set<std::string> registry;
    return registry;
}

inline bool isPackedStruct(const std::string& name) {
    auto& registry = packedStructRegistry();
    if (registry.count(name)) return true;
    const auto dot = name.rfind('.');                       // "Mod.Name" -> "Name"
    return dot != std::string::npos && registry.count(name.substr(dot + 1)) > 0;
}

// `union Name { ... }`: parsed like a struct; the members share storage (see UnionLayout.h).
inline std::unordered_set<std::string>& unionRegistry() {
    static std::unordered_set<std::string> registry;
    return registry;
}

inline bool isUnionName(const std::string& name) {
    auto& registry = unionRegistry();
    if (registry.count(name)) return true;
    const auto dot = name.rfind('.');
    return dot != std::string::npos && registry.count(name.substr(dot + 1)) > 0;
}

// Structs declared by an imported C header: a function pointer stored in one is called by C.
inline std::unordered_set<std::string>& cStructRegistry() {
    static std::unordered_set<std::string> registry;
    return registry;
}

inline bool isCStructName(const std::string& name) {
    auto& registry = cStructRegistry();
    if (registry.count(name)) return true;
    const auto dot = name.rfind('.');
    return dot != std::string::npos && registry.count(name.substr(dot + 1)) > 0;
}

// `name: u32 : 4;` inside a struct: struct name -> field name -> width in bits.
inline std::unordered_map<std::string, std::unordered_map<std::string, unsigned>>& bitfieldRegistry() {
    static std::unordered_map<std::string, std::unordered_map<std::string, unsigned>> registry;
    return registry;
}

inline const std::unordered_map<std::string, unsigned>* bitfieldsOf(const std::string& name) {
    auto& registry = bitfieldRegistry();
    auto it = registry.find(name);
    if (it == registry.end() && name.rfind('.') != std::string::npos) it = registry.find(name.substr(name.rfind('.') + 1));
    return it == registry.end() ? nullptr : &it->second;
}

} // namespace Omogiscript