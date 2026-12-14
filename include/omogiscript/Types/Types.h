#pragma once

#include <vector>
#include <string>
#include <memory>
#include <omogiscript/Target/Target_config.h>
#include <omogiscript/Types/TypeKind.h>
#include <omogiscript/Types/BaseType.h>
#include <omogiscript/Types/DerivedTypes.h>

namespace Omogiscript {

std::shared_ptr<Type> resolveType(const std::vector<std::string>& dataTypes);
std::shared_ptr<Type> resolveFunctionType(const std::vector<std::string>& dataTypes, size_t& index);

} // namespace Omogiscript