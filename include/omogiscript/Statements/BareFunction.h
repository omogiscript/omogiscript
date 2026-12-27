#pragma once
#include <omogiscript/Statements/Statement.h>
#include <omogiscript/Statements/AccessStatements.h>
#include <omogiscript/Statements/AssignmentAndGetterStatements.h>
#include <omogiscript/Expressions/FunctionExpression.h>
#include <omogiscript/Expressions/VariableAccessExpression.h>
#include <omogiscript/Semantic/Symboltable.h>

namespace Omogiscript {

// `fputs(s, stderr)` for `fputs(s, stderr())`: a bare function name (or `C.stderr`) carries its return type, so it
// passes the ordinary checks and C receives the address of the code. True when `source` is such a name, evaluated to
// `value`, for a function that takes nothing and returns something: the forgotten `()`. Callbacks passed as `void*`
// (functions with parameters, or `void` handlers) stay allowed, as does the explicit `name as void*`.
// The caller checks that the destination is a data pointer.
inline bool isUncalledFunction(const std::shared_ptr<Statement>& source, const std::shared_ptr<Expression>& value,
                               SymbolTableType scope) {
    if (!std::dynamic_pointer_cast<GetVariable>(source) && !std::dynamic_pointer_cast<MemberAccess>(source)) return false;
    auto access = std::dynamic_pointer_cast<VariableAccessExpression>(value);
    if (!access) return false;

    // What still marks a function is the name it resolved to: the mangled one, `stderr()`, which no variable can
    // be called. `()` means no parameters.
    const std::string& resolved = access->variableName;
    if (resolved.size() < 2 || resolved.compare(resolved.size() - 2, 2, "()") != 0) return false;

    for (const auto& overload : scope->getOverloads(resolved.substr(0, resolved.size() - 2))) {
        auto function = std::dynamic_pointer_cast<FunctionExpression>(overload);
        if (function && function->mangledName == resolved) {
            return !function->returnType || function->returnType->getKind() != Kind::Void;
        }
    }
    return true;
}

} // namespace Omogiscript
