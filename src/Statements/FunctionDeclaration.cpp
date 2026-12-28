#include <omogiscript/Safety/SafeRegions.h>
#include <omogiscript/Safety/SafeRanges.h>
#include <omogiscript/Statements/Statement.h>
#include <omogiscript/Statements/FunctionStatement.h>
#include <omogiscript/Statements/CallableStatement.h>
#include <omogiscript/Statements/ControlFlowStatements.h>
#include <omogiscript/Statements/ModuleAndImportStatements.h>
#include <omogiscript/Statements/ClassConstructorStatement.h>
#include <omogiscript/Statements/StructConstructorStatement.h>
#include <omogiscript/Statements/AssignmentAndGetterStatements.h>

#include <map>
#include <omogiscript/Core/Core.h>
#include <omogiscript/Semantic/Genericinstantiator.h>
#include <omogiscript/Core/utils.h>
#include <omogiscript/Types/Types.h>
#include <omogiscript/omogiscript_pch.h>
#include <omogiscript/Statements/Statement.h>
#include <omogiscript/Semantic/Symboltable.h>
#include <omogiscript/Expressions/ClassExpression.h>
#include <omogiscript/Expressions/StructExpression.h>
#include <omogiscript/Expressions/CallableExpression.h>
#include <omogiscript/Expressions/FunctionExpression.h>
#include <omogiscript/Expressions/LiteralExpressions.h>
#include <omogiscript/Expressions/FunctionInputExpression.h>
#include <omogiscript/Expressions/VariableAccessExpression.h>

namespace Omogiscript {

// Follows an alias placeholder (`Math.Real`) to the scalar it stands for. Defined in AssignmentsAndGetterStatements.cpp.
void resolveAliasType(std::shared_ptr<Type>& t, const SymbolTableType& scope);

void FunctionDeclaration::registerInScope(SymbolTableType scope) {
    if (isRegistered) {
        return;
    }
    DEBUG_LOG();
    DEBUG_LOG("[Function] Constructing a function '" + name + "' prototype in '" + scope->getName() + "' the return Type is '" + type->toString() + "'.");

    DEBUG_LOG("[Function] Creating a local scope for the function");
    localScope = scope->createChildScope(name);

    if (name == "main") {
        name = "main";
    }

    std::vector<std::shared_ptr<TypeExpression>> genericTypes = createTypeExpressionListFromBoundGenerics();
    for (const auto& genericType : genericTypes) {
        localScope->setConstant(genericType->name, genericType);
    }

    DEBUG_LOG("[Function] Setting the function's return type");
    if (!type) {
        std::vector<std::string> retType = {"void"};
        type = resolveType(retType);
        returnType = type;
    } else if (type->isUnresolved()) {
        if (auto unresolved = std::dynamic_pointer_cast<UnresolvedType>(type)) {
            type = scope->getType(unresolved->joinedTypeString);
            returnType = type;
            rootType = type;
            if (!type) {
                std::string suggestion = Console::formatString(
                    "To resolve this:\n"
                    "1. Verify type '%s' is defined in scope '%s'\n"
                    "2. Check for correct namespace imports\n"
                    "3. Ensure type is declared before use",
                    unresolved->joinedTypeString.c_str(), scope->getName().c_str()
                );
                console.reportError(
                    Console::TYPE_ERROR,
                    Console::formatString("Return type '%s' does not exist in scope '%s'",
                                     unresolved->joinedTypeString.c_str(), scope->getName().c_str()),
                    suggestion,
                    getSpan()
                );
                return;
            }
        }
    } else if (type->isGeneric()) {
        auto resolvedGeneric = resolveGeneric(type->getName());
        if (!resolvedGeneric) {
            console.reportError(
                Console::TYPE_ERROR,
                Console::formatString("Return type parameter '%s' of function '%s' is not bound to a concrete type",
                                 type->getName().c_str(), name.c_str()),
                "To resolve this:\n1. Constrain the type parameter with 'extends'\n2. Call the function with a concrete type, e.g. 'f<i32>(...)'",
                getSpan()
            );
            return;
        }
        type = resolvedGeneric;
        returnType = type;
    } else {
        returnType = type;
    }
    
    // `=> Math.Real`: an alias declared in an imported module is still a placeholder here (this file was parsed
    // before the import registered the alias). Follow it to the scalar so callers and the body agree.
    if (type) {
        auto followed = type;
        resolveAliasType(followed, scope);
        if (followed != type) { type = followed; returnType = followed; rootType = followed; }
    }

    DEBUG_LOG("[Function] Setting the function's body's return type to " + type->toString());
    if (auto typed = std::dynamic_pointer_cast<TypedStatement>(body)) {
        typed->setType(returnType);
    }
    
    setReturnTypes();
    
    DEBUG_LOG("[Function] Extracting argument values for function type construction");
    std::vector<std::shared_ptr<Expression>> argValues;
    bool isVarArg = false;
    
    int paramIndex = 0;
    for (const auto& param : parameters) {
        DEBUG_LOG("[Function] The parameter is '" + param->toString() + "'.");
        if (auto typed = std::dynamic_pointer_cast<TypedStatement>(param)) {
            auto paramType = typed->getType();
            DEBUG_LOG("[Function] Parameter has type '" + (paramType ? paramType->toString() : std::string("<none>")) + "'.");
            
            if (paramType && paramType->isGeneric()) {
                auto resolvedParam = resolveGeneric(paramType->getName());
                if (!resolvedParam) {
                    console.reportError(
                        Console::TYPE_ERROR,
                        Console::formatString("Type parameter '%s' of parameter '%s' is not bound to a concrete type",
                                         paramType->getName().c_str(), param->toString().c_str()),
                        "To resolve this:\n1. Constrain the type parameter with 'extends'\n2. Call the function with a concrete type, e.g. 'f<i32>(...)'",
                        param->getSpan()
                    );
                    return;
                }
                typed->setType(resolvedParam);
            }
            // Parameter declared with an alias name (`s: Math.Real`): follow it to the scalar it stands for.
            if (auto current = typed->getType()) {
                auto followed = current;
                resolveAliasType(followed, localScope);
                if (followed != current) { typed->setType(followed); typed->setRootType(followed); }
            }
        }
        auto result = param->express(localScope);
        if (!result) {
            std::string suggestion = Console::formatString(
                "To resolve this:\n"
                "1. Verify parameter '%s' is correctly defined\n"
                "2. Check parameter type and initialization\n"
                "3. Add debug output for parameter expression",
                param->toString().c_str()
            );
            console.reportError(
                Console::RUNTIME_ERROR,
                Console::formatString("Failed to evaluate parameter '%s'",
                                 param->toString().c_str()),
                suggestion,
                param->getSpan()
            );
            return;
        }
        if (auto paramStmt = std::dynamic_pointer_cast<ParameterStatement>(param)) {
            // Record the parameter as declared in the function's scope: `let n` over parameter `n` is a redeclaration.
            void noteParameterDeclaration(const void* scope, const std::string& name);   // AssignmentsAndGetterStatements.cpp
            noteParameterDeclaration(static_cast<const void*>(localScope.get()), paramStmt->getName());
            if (paramStmt->isVariadic) {
                isVarArg = true;
                DEBUG_LOG("The function is variadic");
            }
            if (auto inputExpr = std::dynamic_pointer_cast<FunctionInputExpression>(result)) {
                inputExpr->isConstant = (paramIndex == 0 && paramStmt->getName() == "this");
            }
        }
        argValues.push_back(result);
        DEBUG_LOG("[Function] Parameter '" + result->name + "' has type " + (result->getType() ? result->getType()->toString() : std::string("<none>")));
        paramIndex++;
    }
    
    DEBUG_LOG("[Function] Passing generic type bindings from function to body block");
    if (auto holder = std::dynamic_pointer_cast<GenericHolder>(body)) {
        holder->inheritGenericsFrom(*this);
    }
    
    extendContextOf(body);
    
    std::vector<std::shared_ptr<Expression>> functionBody = {};

    std::string mangledName = (name == "main" ? "main" : generateMangledName());

    // BUG-012: the mangled name encodes parameters only, so two declarations that differ only in return type
    // collide. Report it instead of letting the last one silently win. Skipped for generic instances,
    // extern and intrinsic declarations. Tracked per declaring scope.
    if (!isExtern && !isIntrinsic && genericTypes.empty() && name != "main" && returnType) {
        static std::map<std::pair<const void*, std::string>, std::string> declaredReturnTypes;
        auto key = std::make_pair(static_cast<const void*>(scope.get()), mangledName);
        const std::string retStr = returnType->toString();
        auto prior = declaredReturnTypes.find(key);
        // A conversion hook (`can as T` / `can implicit as T`) is named "<Type>.operatoras:<T>" or
        // "<Type>.operatorimplicit-as:<T>": a second declaration with the same name and `this` type is a duplicate hook.
        const size_t hookAt = name.find(".operator");
        const bool isCastHook = hookAt != std::string::npos &&
            (name.compare(hookAt + 9, 3, "as:") == 0 || name.compare(hookAt + 9, 12, "implicit-as:") == 0);
        if (prior == declaredReturnTypes.end()) {
            declaredReturnTypes[key] = retStr;
        } else if (isCastHook) {
            const bool implicitHook = name.compare(hookAt + 9, 12, "implicit-as:") == 0;
            console.reportError(
                Console::SEMANTIC_ERROR,
                "Type '" + name.substr(0, hookAt) + "' already has a conversion 'can " + std::string(implicitHook ? "implicit as " : "as ") +
                    name.substr(name.find(':', hookAt) + 1) + "'",
                "To resolve this:\n1. Keep one `can as T` per target type\n2. Remove or merge the duplicate",
                getSpan()
            );
            mangledName += "$dup";   // keep it distinct so its body does not overwrite the first hook's
        } else if (prior->second != retStr) {
            console.reportError(
                Console::TYPE_ERROR,
                Console::formatString("Function '%s' is already declared with the same parameters and return type '%s'; overloads cannot differ only by return type (this one returns '%s')",
                                 mangledName.c_str(), prior->second.c_str(), retStr.c_str()),
                "To resolve this:\n1. Give the functions different names\n2. Or change the parameter types so the overloads differ",
                getSpan()
            );
            mangledName += "$ret:" + retStr;   // keep it distinct so its body does not overwrite the first declaration's
        }
    }

    // Build the FunctionType object from param types and return type
    DEBUG_LOG("[Function] Building the function type");
    std::vector<std::shared_ptr<Type>> paramTypes;
    for (const auto& arg : argValues) {
        paramTypes.push_back(arg->getType());
    }
    
    DEBUG_LOG("[Function] Creating FunctionValue");
    auto functionVal = std::make_shared<FunctionExpression>(name, mangledName, returnType, functionBody, argValues, paramTypes, isVarArg);
    functionVal->mangledName = mangledName;
    functionVal->windowsDynamic = libraryPaths.windowsDynamic;
    functionVal->windowsStatic = libraryPaths.windowsStatic;
    functionVal->linuxShared = libraryPaths.linuxShared;
    functionVal->linuxStatic = libraryPaths.linuxStatic;
    functionVal->macosShared = libraryPaths.macosShared;
    functionVal->macosStatic = libraryPaths.macosStatic;
    functionVal->genericDynamic = libraryPaths.genericDynamic;
    functionVal->genericStatic = libraryPaths.genericStatic;
    functionVal->isExtern = isExtern;
    functionVal->externName = externName;
    functionVal->isIntrinsic = isIntrinsic;
    functionVal->intrinsicName = intrinsicName;
    functionVal->isVarArg = isVarArg;
    functionVal->isMove = isMove;
    functionVal->moveArena = moveArena;

    DEBUG_LOG("[Function] Storing overloaded function in scope '" + scope->getName() + "' under base name: " + name + " (mangled as: " + mangledName + ")");
    
    scope->addOverloadable(name, functionVal);
    this->mangledName = mangledName;
    isRegistered = true;
}

// --safety-check: the function whose body is being checked, so a parameter that keeps array indexes in bounds
// can be settled against the callers (SafeRanges.h). Virtual, extern, abstract and `main` functions can be
// called from places the check can't see, so they keep their in-function warnings.
static SafeRanges::FunctionScope makeFunctionScope(const std::shared_ptr<FunctionExpression>& fe) {
    std::vector<std::string> params;
    for (const auto& parameter : fe->parameters) {
        auto in = std::dynamic_pointer_cast<FunctionInputExpression>(parameter);
        params.push_back(in ? in->getName() : std::string());
    }
    const bool visible = !fe->isVirtual && !fe->isOverride && !fe->isAbstract && !fe->isExtern &&
                         !fe->isIntrinsic && fe->name != "main";
    return SafeRanges::FunctionScope(SafeRegions::checkEverything(), fe->mangledName, fe->name, std::move(params), visible);
}

void FunctionDeclaration::compileBody(SymbolTableType scope) {
    if (bodyCompiled) {
        return;
    }
    SafeRegions::EnterFunction inFunction(localScope.get());

    auto overloads = scope->getOverloads(name);
    if (!overloads.empty()) {
        for (const auto& overload : overloads) {
            if (auto funcExpr = std::dynamic_pointer_cast<FunctionExpression>(overload)) {
                // if is external function don't add an args count parameter and change the variadic to an array
                if (!isExtern && !isIntrinsic) {
                    for (const auto& parameter : funcExpr->parameters) {
                        auto param = std::dynamic_pointer_cast<FunctionInputExpression>(parameter);
                        if (param && param->isVariadic) {
                            // override the variadic's name with a static array
                            auto argsCount = std::make_shared<Integer<int>>(0);
                            auto argsArray = std::make_shared<ArrayExpression>(param->getType());
                            DEBUG_LOG("The variadic parameter's name is '" + param->getName() + "' of type '" + param->getType()->toString() + "'.");
                            localScope->set(param->getName() + "_count", argsCount);
                            localScope->set(param->getName(), argsArray);
                            break;
                        }
                    }
                }
                if (mangledName == funcExpr->mangledName) {
                    body->isGlobal = false;
                    auto safetyScope = makeFunctionScope(funcExpr);
                    std::vector<std::shared_ptr<Expression>> functionBody = body->expressAsVector(localScope);
                    funcExpr->body = functionBody;
                }
            }
        }
    } else {
        body->isGlobal = false;
        auto funcExpr = std::dynamic_pointer_cast<FunctionExpression>(scope->get(name));
        if (!funcExpr) {
            std::string suggestion = Console::formatString(
                "To resolve this:\n"
                "1. Ensure function '%s' is registered in scope '%s'\n"
                "2. Check for correct function declaration\n"
                "3. Verify scope hierarchy",
                name.c_str(), scope->getName().c_str()
            );
            console.reportError(
                Console::RUNTIME_ERROR,
                Console::formatString("Function '%s' not found in scope '%s'",
                                 name.c_str(), scope->getName().c_str()),
                suggestion,
                getSpan()
            );
            return;
        }
        auto safetyScope = makeFunctionScope(funcExpr);
        std::vector<std::shared_ptr<Expression>> functionBody = body->expressAsVector(localScope);
        funcExpr->body = functionBody;
    }

    bodyCompiled = true;
}

std::shared_ptr<Expression> ASTUntypedLambda::express(SymbolTableType scope) {
    if (!expected || expected->parameterTypes.size() != paramNames.size()) {
        console.reportError(Console::TYPE_ERROR,
            "Cannot work out the parameter types of this lambda",
            "To resolve this:\n1. Pass it straight to a function (not a method) whose parameter is `fn(...)` or "
            "`closure(...)` with the same number of parameters\n"
            "2. Or declare it first: let f: fn(int) => int = (x: int) => x * 2;",
            getSpan());
        return nullptr;
    }
    std::vector<std::shared_ptr<Statement>> parameters;
    for (size_t i = 0; i < paramNames.size(); ++i) {
        auto param = std::make_shared<ParameterStatement>(paramNames[i], nullptr, false);
        param->setType(expected->parameterTypes[i]);
        param->setSpan(getSpan());
        parameters.push_back(param);
    }
    auto returnType = expected->returnType ? expected->returnType : resolveType({"void"});
    auto block = std::dynamic_pointer_cast<BlockStatement>(body);
    if (!block) {
        std::vector<std::shared_ptr<Statement>> stmts;
        if (returnType->isVoidLike()) stmts.push_back(body);
        else stmts.push_back(std::make_shared<ReturnStatement>(body));
        block = std::make_shared<BlockStatement>(stmts);
    }
    auto function = std::make_shared<FunctionDeclaration>(name, parameters, block, returnType);
    function->setSpan(getSpan());
    extendContextOf(function);
    auto result = function->express(scope);
    if (result) this->type = result->getType();
    return result;
}

// A type that needs no other declaration: a scalar, or a pointer to one.
static bool needsNoDeclaration(const std::shared_ptr<Type>& t) {
    if (!t) return true;
    if (t->isUnresolved() || t->isGeneric()) return false;
    if (std::dynamic_pointer_cast<UserDefinedType>(t) || std::dynamic_pointer_cast<FunctionType>(t)) return false;
    if (t->isPointer()) return needsNoDeclaration(t->getPointeeType());
    // containers (arrays, optionals) may wrap a user type
    return t->getPointeeType() == nullptr;
}

// Fields only, all of types that need no other declaration, and not generic.
static bool isPlainStruct(const std::shared_ptr<ConstructStructPrototype>& s) {
    if (!s || !s->getTypeParams().empty()) return false;
    for (const auto& member : s->getBody()) {
        auto field = std::dynamic_pointer_cast<ParameterStatement>(member);
        if (!field || !needsNoDeclaration(field->getType())) return false;
    }
    return true;
}

// A free function whose signature can be registered before anything else in the file exists.
static bool canRegisterEarly(const std::shared_ptr<FunctionDeclaration>& f) {
    if (!f || f->isGenericTemplate || !f->typeParams.empty() || f->isExtern || f->isIntrinsic) return false;
    const std::string name = f->getName();
    if (name == "main" || name.find('.') != std::string::npos) return false;
    if (!needsNoDeclaration(f->getType())) return false;
    for (const auto& parameter : f->parameters) {
        auto p = std::dynamic_pointer_cast<ParameterStatement>(parameter);
        if (!p || p->isVariadic || p->defaultValue || !needsNoDeclaration(p->getType())) return false;
    }
    return true;
}

HoistedDeclarations hoistDeclarations(const std::vector<std::shared_ptr<Statement>>& statements, SymbolTableType scope) {
    HoistedDeclarations result;
    auto add = [&](const std::shared_ptr<Expression>& e) {
        result.expressions.push_back(e);
        result.generated.insert(e.get());
    };
    for (const auto& stmt : statements) {
        auto s = std::dynamic_pointer_cast<ConstructStructPrototype>(stmt);
        if (!isPlainStruct(s)) continue;
        if (auto e = s->express(scope)) add(e);
        result.expressed.insert(s.get());
    }
    for (const auto& stmt : statements) {
        auto f = std::dynamic_pointer_cast<FunctionDeclaration>(stmt);
        if (!canRegisterEarly(f)) continue;
        f->registerInScope(scope);   // signature only; express() compiles the body in its usual place
        for (const auto& overload : scope->getOverloads(f->getName())) {
            auto fe = std::dynamic_pointer_cast<FunctionExpression>(overload);
            if (fe && fe->mangledName == f->mangledName) {
                fe->setSpan(f->getSpan());
                add(fe);
                break;
            }
        }
    }
    return result;
}

std::shared_ptr<Expression> FunctionDeclaration::express(SymbolTableType scope) {
    setSpanFromPosition(span.start.line, span.start.col, span.start.filePath);

    if (isGenericTemplate) {
        // Keep an untouched copy (clone() drops typeParams) and the declaring scope; nothing is
        // registered or compiled until a call site asks for a concrete instance.
        if (!isRegistered) {
            auto copy = std::dynamic_pointer_cast<FunctionDeclaration>(clone());
            copy->typeParams = typeParams;
            copy->isStatic = isStatic;
            copy->setSpan(getSpan());
            GenericInstantiator::registerFunctionTemplate(name, copy, scope);
            isRegistered = true;
        }
        return BlockStatement::create()->express(scope);   // empty block: same result as a function with no specializations
    }

    registerInScope(scope);
    
    if (!isExtern && !isIntrinsic) {
        compileBody(scope);
    }
    
    auto overloads = scope->getOverloads(name);
    for (const auto& overload : overloads) {
        if (auto funcExpr = std::dynamic_pointer_cast<FunctionExpression>(overload)) {
            if (mangledName == funcExpr->mangledName) {
                funcExpr->setSpan(this->getSpan());
                return funcExpr;
            }
        }
    }
    
    std::string suggestion = Console::formatString(
        "To resolve this:\n"
        "1. Verify function '%s' is correctly defined\n"
        "2. Check for matching mangled name '%s'\n"
        "3. Ensure function is registered in scope '%s'",
        name.c_str(), mangledName.c_str(), scope->getName().c_str()
    );
    console.reportError(
        Console::RUNTIME_ERROR,
        Console::formatString("Failed compiling an overload '%s' for function / method '%s'",
                         mangledName.c_str(), name.c_str()),
        suggestion,
        getSpan()
    );
    return nullptr;
}

std::string FunctionDeclaration::generateMangledName() const {
    std::string mangled = name + "(";
    for (size_t i = 0; i < parameters.size(); ++i) {
        if (auto typed = std::dynamic_pointer_cast<TypedStatement>(parameters[i])) {
            auto paramType = typed->getType();
            if (paramType) {
                if (paramType->isPointer()) {
                    auto baseType = paramType->getPointeeType();
                    mangled += baseType ? (baseType->toString() + "*") : "void*";
                } else {
                    mangled += paramType->toString();
                }
            } else {
                mangled += "unknown";
            }
        } else {
            mangled += "any";
        }
        if (i < parameters.size() - 1) mangled += ",";
    }
    mangled += ")";
    return mangled;
}

void FunctionDeclaration::setReturnTypes() {
    DEBUG_LOG("[Function] Setting the function's return type to " + returnType->toString());
    std::shared_ptr<Type> funcReturnType = getType();

    for (const auto& stmt : body->statements) {
        setReturnTypesInStatement(stmt, funcReturnType);
    }
}

void FunctionDeclaration::setReturnTypesInStatement(
    const std::shared_ptr<Statement>& stmt, 
    std::shared_ptr<Type> returnType
) {
    if (auto retStmt = std::dynamic_pointer_cast<ReturnStatement>(stmt)) {
        retStmt->setType(returnType);
        return;
    }

    if (auto block = std::dynamic_pointer_cast<BlockStatement>(stmt)) {
        for (const auto& subStmt : block->statements) {
            setReturnTypesInStatement(subStmt, returnType);
        }
    }
}

} // namespace Omogiscript