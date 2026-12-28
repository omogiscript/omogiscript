// MemberAccessStatement.cpp
#include <unordered_set>
#include <omogiscript/Statements/Statement.h>
#include <omogiscript/Statements/AccessStatements.h>
#include <omogiscript/Statements/LiteralStatements.h>
#include <omogiscript/Types/DerivedTypes.h>
#include <omogiscript/Statements/ControlFlowStatements.h>
#include <omogiscript/Statements/ExpressionStatements.h>
#include <omogiscript/Statements/CallableStatement.h>
#include <omogiscript/Statements/AssignmentAndGetterStatements.h>
#include <omogiscript/Statements/ClassConstructorStatement.h>

#include <omogiscript/Semantic/Genericinstantiator.h>
#include <omogiscript/Expressions/ClassExpression.h>
#include <omogiscript/Expressions/FunctionExpression.h>
#include <omogiscript/Expressions/FunctionInputExpression.h>
#include <omogiscript/Expressions/StructExpression.h>
#include <omogiscript/Expressions/AccessExpressions.h>
#include <omogiscript/Expressions/AggregateExpressions.h>
#include <omogiscript/Expressions/AssignmentExpression.h>
#include <omogiscript/Statements/ModuleAndImportStatements.h>
#include <omogiscript/Expressions/VariableAccessExpression.h>

#include <omogiscript/Core/Core.h>
#include <omogiscript/Core/utils.h>
#include <omogiscript/omogiscript_pch.h>
#include <omogiscript/Semantic/Symboltable.h>
#include <omogiscript/Semantic/MemberSuggestions.h>
#include <omogiscript/Safety/SafeRegions.h>
#include <omogiscript/Safety/NullCheckLint.h>
#include <omogiscript/Expressions/EntityExpressions.h>
#include <omogiscript/Expressions/NullableExpressions.h>   // NEW: NullableValueExpression, NullableValueOrExpression

namespace Omogiscript {

// Follows an alias placeholder (`Math.Real`) to the scalar it stands for. Defined in AssignmentsAndGetterStatements.cpp.
void resolveAliasType(std::shared_ptr<Type>& t, const SymbolTableType& scope);

namespace {
// `Stats?` has no members of its own: member lookups (fields and methods) go through the wrapped
// type, otherwise the base type name comes out as "<null>" and `r.report()` is looked up as
// "<null>.report".
std::shared_ptr<Type> unwrapNullableType(std::shared_ptr<Type> t) {
    while (auto nullable = std::dynamic_pointer_cast<NullableType>(t)) {
        if (!nullable->innerType) break;
        t = nullable->innerType;
    }
    return t;
}

// `Alias.NAME` where `Alias` is `module Alias = import ...;` and NAME is a module-level variable,
// constant or function-pointer variable. Module-level variables are stored in scope under their BARE
// name only (see CreateModule::reinterprateStatement), so the alias-qualified lookup used for
// functions never finds them, and the alias itself has no type ("<null>"). Returns the module if
// `alias` names one that declares `member`, else nullptr.
std::shared_ptr<ModuleExpression> findModuleWithMember(SymbolTableType scope, const std::string& alias,
                                                       const std::vector<std::string>& accessContext,
                                                       const std::string& member) {
    if (alias.empty()) return nullptr;
    std::vector<std::string> candidates{alias};
    std::string qualified;
    for (const auto& context : accessContext) {
        if (!qualified.empty()) qualified += ".";
        qualified += context;
        candidates.push_back(qualified + "." + alias);
    }
    for (const auto& name : candidates) {
        if (auto mod = std::dynamic_pointer_cast<ModuleExpression>(scope->get(name))) {
            if (mod->getMember(member)) return mod;
        }
    }
    return nullptr;
}

// The scope key for `alias.member`: the selected module's own unique name for it.
// Entries not in `globals` (externs) are still stored under their bare name.
std::string moduleVariableName(const std::shared_ptr<ModuleExpression>& module, const std::string& member) {
    auto it = module->globals.find(member);
    return it == module->globals.end() ? member : it->second;
}
} // namespace

bool isStaticClassMember(const std::string& className, const std::string& member);   // PrototypeStatements.cpp

// Nearest base class (not `className` itself) that declares the method `method`; empty when none does.
std::string findMethodOwnerInBases(SymbolTableType scope, const std::string& className, const std::string& method) {
    std::unordered_set<std::string> seen{ className };
    std::string current = className;
    while (true) {
        auto base = getBaseClassType(scope, current);
        if (!base || !seen.insert(base->name).second) return "";
        const std::string qualified = base->name + "." + method;
        if (scope->get(qualified) || !scope->getOverloads(qualified).empty()) return base->name;
        current = base->name;
    }
}

MemberAccess::MemberAccess(const std::string& obj, const std::string& member, std::shared_ptr<Statement> assignVal) {
    this->objectName = obj;
    this->memberName = member;
    this->name = obj;
    setAssignmentValueTo(assignVal);
}

MemberAccess::MemberAccess(std::shared_ptr<Statement> obj, const std::string& member, std::shared_ptr<Statement> assignVal) {
    this->expr = obj;
    this->object = obj;
    this->memberName = member;
    // The object may be any expression (`(a + b).x`, `f().x`, a chained operator rewrite like `("[" + a) + "]"`);
    // express() evaluates it through `object`. `name` is only a convenience for plain named objects, and the
    // constructor has no span yet, so it must not report an error here.
    if (auto named = std::dynamic_pointer_cast<NamedStatement>(obj)) {
        this->name = named->getName();
    }
    setAssignmentValueTo(assignVal);
}

// Public methods
const std::shared_ptr<Statement>& MemberAccess::getObject() const {
    return object;
}

std::shared_ptr<Statement> MemberAccess::clone() const {
    auto cloned = object
        ? std::make_shared<MemberAccess>(expr->clone(), memberName, assignmentValue ? assignmentValue->clone() : nullptr)
        : std::make_shared<MemberAccess>(objectName, memberName, assignmentValue ? assignmentValue->clone() : nullptr);

    cloned->arguments.reserve(arguments.size());
    for (const auto& arg : arguments) {
        cloned->arguments.push_back(arg->clone());
    }
    cloned->isCall = isCall;
    cloned->setSpan(getSpan());
    return cloned;
}

std::shared_ptr<Statement> MemberAccess::evaluate(SymbolTableType scope) {
    return nullptr; // Evaluation logic to be filled
}

// JS-style printing. `C.println(a, b)` prints the values separated by spaces; a struct or fixed array is printed
// field by field. It is rewritten here into one `print` call per piece, so Console.oms needs no variadics.
// Str.String is a struct, but it prints as its text (Console has overloads for it).
static bool isTextStruct(const std::string& typeName) {
    return typeName == "String" || (typeName.size() > 7 && typeName.compare(typeName.size() - 7, 7, ".String") == 0);
}

std::unordered_map<std::string, std::vector<std::pair<std::string, std::shared_ptr<Type>>>>& classPrintFields();

// char*, u8* and i8* are text.
static bool isTextByte(const std::shared_ptr<Type>& type) { return type && (type->isChar() || type->isInteger(8)); }

static bool isListType(const std::string& typeName) {
    const size_t dot = typeName.rfind('.');
    return typeName.compare(dot == std::string::npos ? 0 : dot + 1, 5, "List_") == 0;
}

// Does printing this type need the rewrite? (Anything Console has no overload for.)
static bool needsPieces(const std::shared_ptr<Type>& type, SymbolTableType scope) {
    if (!type || isTextStruct(type->toString())) return false;
    if (type->isFunction() || type->isNullable()) return true;
    if (type->isPointer()) return type->getPointeeType() && !isTextByte(type->getPointeeType());
    if (type->isFixedArray()) return type->getElementType() && !type->getElementType()->isChar();
    return classPrintFields().count(type->toString()) ||
           std::dynamic_pointer_cast<StructExpression>(scope->get(type->toString()));
}

static void addPrintPieces(const std::string& alias, const std::shared_ptr<Statement>& value,
                           const std::shared_ptr<Type>& type, SymbolTableType scope, const FileSpan& span,
                           std::vector<std::shared_ptr<Statement>>& out, int depth) {
    auto emit = [&](std::shared_ptr<Statement> arg) {
        std::vector<std::shared_ptr<Statement>> args{arg};
        const std::string callee = alias + ".print";
        auto self = std::make_shared<GetVariable>(callee);
        self->setSpan(span);
        auto call = std::make_shared<Call>(self, callee, args);
        call->setSpan(span);
        out.push_back(call);
    };
    auto text = [&](const std::string& s) {
        auto literal = std::make_shared<StringLiteral>(std::u32string(s.begin(), s.end()));
        literal->setSpan(span);
        emit(literal);
    };
    // `if (condition) { whenTrue } else { otherwise }`
    auto branch = [&](std::shared_ptr<Statement> condition, std::vector<std::shared_ptr<Statement>> whenTrue,
                      std::vector<std::shared_ptr<Statement>> otherwise) {
        auto yes = std::make_shared<BlockStatement>(whenTrue);
        yes->setSpan(span);
        std::shared_ptr<BlockStatement> no;
        if (!otherwise.empty()) { no = std::make_shared<BlockStatement>(otherwise); no->setSpan(span); }
        auto statement = std::make_shared<IfStatement>(std::vector<std::shared_ptr<Statement>>{condition},
                                                       std::vector<std::shared_ptr<BlockStatement>>{yes}, no);
        statement->setSpan(span);
        out.push_back(statement);
    };
    auto compare = [&](std::shared_ptr<Statement> left, TokenTypes op, std::shared_ptr<Statement> right) {
        auto binary = std::make_shared<ASTBinaryExpression>(left, Token(op, op == TokenTypes::Equals ? "==" : "<"), right);
        binary->setSpan(span);
        return binary;
    };
    auto field = [&](const std::string& name) {
        auto access = std::make_shared<MemberAccess>(value, name);
        access->setSpan(span);
        return access;
    };
    auto words = [&](const std::string& s, std::vector<std::shared_ptr<Statement>>& into) {
        const size_t before = out.size();
        text(s);
        into.insert(into.end(), out.begin() + before, out.end());
        out.resize(before);
    };

    if (type && type->isFunction()) {
        auto named = std::dynamic_pointer_cast<GetVariable>(value);
        text(named ? "[Function: " + named->getName() + "]" : "[Function]");
        return;
    }
    if (type && type->isNullable()) {
        std::vector<std::shared_ptr<Statement>> empty, present;
        words("null", empty);
        auto inner = std::dynamic_pointer_cast<NullableType>(type);
        addPrintPieces(alias, field("value"), inner ? inner->getElementType() : nullptr, scope, span, present, depth + 1);
        auto null = std::make_shared<Null>();
        null->setSpan(span);
        branch(compare(value, TokenTypes::Equals, null), empty, present);
        return;
    }
    if (type && type->isPointer() && type->getPointeeType()) {
        const auto pointee = type->getPointeeType();
        std::vector<std::shared_ptr<Statement>> empty, present;
        words("null", empty);
        const std::string target = pointee->toString();
        if (isTextByte(pointee)) {
            const size_t before = out.size();
            emit(value);
            present.assign(out.begin() + before, out.end());
            out.resize(before);
        } else if (depth < 4 && (classPrintFields().count(target) ||
                                 std::dynamic_pointer_cast<StructExpression>(scope->get(target)))) {
            addPrintPieces(alias, value, pointee, scope, span, present, depth + 1);
        } else {
            words("<pointer>", present);
        }
        auto zero = std::make_shared<Nullptr>();
        zero->setSpan(span);
        branch(compare(value, TokenTypes::Equals, zero), empty, present);
        return;
    }
    if (type && isListType(type->toString())) {
        auto list = std::dynamic_pointer_cast<StructExpression>(scope->get(type->toString()));
        if (!list || depth >= 2 || list->parameters.empty() || !list->parameters[0]->type->getPointeeType()) {
            text("[...]");
            return;
        }
        const auto element = list->parameters[0]->type->getPointeeType();
        auto number = [&](int n) {
            auto literal = std::make_shared<IntegerLiteral>(n);
            literal->setSpan(span);
            return literal;
        };
        text("[");
        for (int i = 0; i < 32; ++i) {
            std::vector<std::shared_ptr<Statement>> one;
            if (i) words(", ", one);
            auto item = std::make_shared<IndexAccess>(field("data"), number(i));
            item->setSpan(span);
            addPrintPieces(alias, item, element, scope, span, one, depth + 1);
            branch(compare(number(i), TokenTypes::LessThan, field("len")), one, {});
        }
        std::vector<std::shared_ptr<Statement>> more;
        words(", ...", more);
        branch(compare(number(32), TokenTypes::LessThan, field("len")), more, {});
        text("]");
        return;
    }
    if (type && classPrintFields().count(type->toString())) {
        if (depth >= 4) { text(type->toString() + " { ... }"); return; }
        text(type->toString() + " {");
        const auto fields = classPrintFields()[type->toString()];
        for (size_t i = 0; i < fields.size(); ++i) {
            text((i ? ", " : " ") + fields[i].first + ": ");
            addPrintPieces(alias, field(fields[i].first), fields[i].second, scope, span, out, depth + 1);
        }
        text(" }");
        return;
    }

    if (type && type->isFixedArray() && type->getElementType() && !type->getElementType()->isChar()) {
        const size_t size = std::static_pointer_cast<FixedArrayType>(type)->size;
        const size_t shown = std::min<size_t>(size, 32);     // long arrays are cut off, as in JS
        text("[");
        for (size_t i = 0; i < shown; ++i) {
            if (i) text(", ");
            auto index = std::make_shared<IntegerLiteral>(static_cast<int64_t>(i));
            auto element = std::make_shared<IndexAccess>(value, index);
            element->setSpan(span);
            addPrintPieces(alias, element, type->getElementType(), scope, span, out, depth + 1);
        }
        text(size > shown ? ", ...]" : "]");
        return;
    }
    auto layout = type && !isTextStruct(type->toString()) ? std::dynamic_pointer_cast<StructExpression>(scope->get(type->toString())) : nullptr;
    if (layout && depth >= 4) { text(layout->structName + " { ... }"); return; }
    if (layout) {
        text(layout->structName + " { ");
        for (size_t i = 0; i < layout->elementNames.size() && i < layout->parameters.size(); ++i) {
            if (i) text(", ");
            text(layout->elementNames[i] + ": ");
            addPrintPieces(alias, field(layout->elementNames[i]), layout->parameters[i]->type, scope, span, out, depth + 1);
        }
        text(" }");
        return;
    }
    emit(value);
}

std::shared_ptr<Expression> MemberAccess::express(SymbolTableType scope) {
    setSpanFromPosition(span.start.line, span.start.col, span.start.filePath);
    
    // `Q.f(x)` on a generic function of module Q: run it as the bare call, which infers the type arguments.
    if (isMethodCall()) {
        std::string alias = objectName;
        if (auto getter = std::dynamic_pointer_cast<GetVariable>(object)) alias = getter->getName();
        else if (object) alias.clear();
        const bool printing = memberName == "println" || memberName == "print" || memberName == "log";
        if (printing && !arguments.empty() && !alias.empty() &&
            std::dynamic_pointer_cast<ModuleExpression>(scope->get(alias)) &&
            !scope->getOverloads(alias + ".printString").empty()) {       // the Console module
            std::vector<std::shared_ptr<Type>> types;
            bool special = false;
            // Variables, fields and elements are safe to look at twice. A call is not, so when its result needs
            // the rewrite it is stored in a hidden local first and that is printed.
            auto printed = arguments;
            std::vector<std::shared_ptr<Statement>> temporaries;
            for (size_t i = 0; i < arguments.size(); ++i) {
                const auto& argument = arguments[i];
                std::shared_ptr<Type> argumentType;
                if (std::dynamic_pointer_cast<GetVariable>(argument) || std::dynamic_pointer_cast<IndexAccess>(argument) ||
                    (std::dynamic_pointer_cast<MemberAccess>(argument) &&
                     !std::dynamic_pointer_cast<MemberAccess>(argument)->isMethodCall())) {
                    if (auto expressed = argument->express(scope)) argumentType = expressed->type;
                } else if (std::dynamic_pointer_cast<Call>(argument) || std::dynamic_pointer_cast<MemberAccess>(argument)) {
                    auto expressed = argument->express(scope);
                    if (expressed && needsPieces(expressed->type, scope)) {
                        static int counter = 0;
                        const std::string name = "__print" + std::to_string(counter++);
                        auto local = std::make_shared<AssignVariable>(name, expressed->type, argument);
                        local->setSpan(getSpan());
                        temporaries.push_back(local);
                        auto read = std::make_shared<GetVariable>(name);
                        read->setSpan(getSpan());
                        printed[i] = read;
                        argumentType = expressed->type;
                    }
                }
                types.push_back(argumentType);
                if (needsPieces(argumentType, scope)) special = true;
            }
            // `println(x, 2)` still means "x with 2 decimals" when x is a float.
            const bool decimals = arguments.size() == 2 && std::dynamic_pointer_cast<IntegerLiteral>(arguments[1]) &&
                                  (std::dynamic_pointer_cast<FloatLiteral>(arguments[0]) ||
                                   (types[0] && types[0]->isFloat()) ||
                                   (!types[0] && !std::dynamic_pointer_cast<StringLiteral>(arguments[0]) &&
                                    !std::dynamic_pointer_cast<IntegerLiteral>(arguments[0])));
            if (special || (arguments.size() > 1 && !decimals)) {
                std::vector<std::shared_ptr<Statement>> pieces = temporaries;
                for (size_t i = 0; i < arguments.size(); ++i) {
                    if (i) addPrintPieces(alias, std::make_shared<StringLiteral>(U" "), nullptr, scope, getSpan(), pieces, 0);
                    addPrintPieces(alias, printed[i], types[i], scope, getSpan(), pieces, 0);
                }
                if (memberName != "print")
                    addPrintPieces(alias, std::make_shared<StringLiteral>(U"\n"), nullptr, scope, getSpan(), pieces, 0);
                auto block = std::make_shared<BlockStatement>(pieces);
                block->isGlobal = false;   // the hidden locals belong to this function, not to the file
                block->setSpan(getSpan());
                return block->express(scope);
            }
        }
        if (!alias.empty() && std::dynamic_pointer_cast<ModuleExpression>(scope->get(alias)) &&
            scope->getOverloads(alias + "." + memberName).empty() &&
            GenericInstantiator::namesFunctionTemplate(memberName)) {
            auto args = arguments;
            auto call = std::make_shared<Call>(memberName, args);
            call->setSpan(getSpan());
            return call->express(scope);
        }
    }

    // Validate access context chain
    validateAccessChain(scope);

    // Enum member: `Color.Green` is the enumerator's integer constant.
    {
        std::string enumBaseName;
        if (!object) {
            enumBaseName = objectName;
        } else if (auto getter = std::dynamic_pointer_cast<GetVariable>(object)) {
            enumBaseName = getter->getName();
        } else if (auto inner = std::dynamic_pointer_cast<MemberAccess>(object)) {
            // `M.K.B`: an enum reached through the module that declares it.
            if (auto module = std::dynamic_pointer_cast<GetVariable>(inner->object))
                enumBaseName = module->getName() + "." + inner->memberName;
        }
        if (!enumBaseName.empty() && !isMethodCall() && arguments.empty()) {
            if (auto enumExpr = std::dynamic_pointer_cast<EnumExpression>(scope->get(enumBaseName))) {
                if (!enumExpr->enumerators.count(memberName)) {
                    std::string available;
                    for (const auto& entry : enumExpr->enumerators) {
                        available += " - " + entry.first + "\n";
                    }
                    console.reportError(
                        Console::TYPE_ERROR,
                        "Enum '" + enumBaseName + "' has no member '" + memberName + "'",
                        "To fix this:\n1. Check spelling of '" + memberName + "'\n2. Available members:\n" + available,
                        getSpan()
                    );
                    return nullptr;
                }
                auto constant = enumExpr->getExpression(memberName);
                if (!constant) return nullptr;
                if (auto copy = constant->clone()) constant = copy;
                constant->setSpan(getSpan());
                return constant;
            }
        }
    }
    
    // Step 7: `Class.method(args)` on a class NAME calls a static method: no receiver, no `this`. An instance method
    // called this way is an error; anything that is not a member of the class falls through to the normal paths.
    {
        std::string clsName;
        if (!object) {
            clsName = objectName;
        } else if (auto getter = std::dynamic_pointer_cast<GetVariable>(object)) {
            clsName = getter->getName();
        }
        const bool isClassName = !clsName.empty() && std::dynamic_pointer_cast<ClassExpression>(scope->get(clsName));

        // Step 7b: `Class.field` / `Class.field = v` reads or writes the static field's hidden global "Owner.field"
        // (Owner = the class or the nearest base that declares it).
        if (isClassName && !isMethodCall() && arguments.empty()) {
            std::string fieldOwner;
            std::string cur = clsName;
            for (int depth = 0; depth < 64 && !cur.empty(); ++depth) {
                if (isStaticClassMember(cur, memberName) && scope->get(cur + "." + memberName)) { fieldOwner = cur; break; }
                auto b = getBaseClassType(scope, cur);
                cur = b ? b->name : std::string();
            }
            if (!fieldOwner.empty()) {
                const std::string full = fieldOwner + "." + memberName;
                if (!checkClassMemberAccess(scope, fieldOwner, memberName, getSpan())) return nullptr;
                if (assignmentValue) {
                    std::shared_ptr<Type> existingType;
                    if (auto existing = scope->get(full)) existingType = existing->getType();
                    auto assign = std::make_shared<AssignVariable>(full, existingType, assignmentValue, /*isReassign=*/true);
                    assign->setSpan(this->getSpan());
                    return assign->express(scope);
                }
                auto fieldGet = std::make_shared<GetVariable>(full);
                fieldGet->setSpan(this->getSpan());
                auto fieldResult = fieldGet->express(scope);
                if (fieldResult && fieldResult->getType()) this->type = fieldResult->getType();
                return fieldResult;
            }
        }

        if (isClassName && (isMethodCall() || !arguments.empty()) &&
            memberName != "constructor" && memberName != "destructor") {
            std::string owner = clsName;
            const std::string qualified = clsName + "." + memberName;
            bool found = scope->get(qualified) || !scope->getOverloads(qualified).empty();
            if (!found) {
                owner = findMethodOwnerInBases(scope, clsName, memberName);
                found = !owner.empty();
            }
            if (found) {
                if (!isStaticClassMember(owner, memberName)) {
                    console.reportError(
                        Console::SEMANTIC_ERROR,
                        "Method '" + owner + "." + memberName + "' is not static, so it cannot be called on the class name '" + clsName + "'",
                        "To resolve this:\n1. Call it on an instance: `obj." + memberName + "(...)`\n"
                        "2. Or declare it `static` in '" + owner + "'",
                        getSpan());
                    return nullptr;
                }
                if (!checkClassMemberAccess(scope, owner, memberName, getSpan())) return nullptr;
                auto staticCall = std::make_shared<Call>(owner + "." + memberName, arguments);
                staticCall->setSpan(this->getSpan());
                auto staticResult = staticCall->express(scope);
                if (staticResult && staticResult->getType()) this->type = staticResult->getType();
                return staticResult;
            }
        }
    }

    // Get base expression and type info using public methods
    std::shared_ptr<Expression> baseExpr;
    std::string baseTypeName;
    std::string resolvedObjectName;
    
    // Resolve base expression manually since resolveBaseExpression might be private
    DEBUG_LOG("The object is " + (object ? object->toString() : "null"));
    
    if (!object) {
        // Handle string-based object name
        auto expr = scope->get(objectName);
        if (!expr) {
            console.reportError(Console::SEMANTIC_ERROR, "Variable '" + objectName + "' not found in scope", getSpan());
            return nullptr;
        }
        baseExpr = std::make_shared<VariableAccessExpression>(scope->resolveName(objectName), expr->getType());
        baseTypeName = extractTypeName(unwrapNullableType(expr->getType()));
        resolvedObjectName = objectName;
    } else {
        // Handle expression-based object
        baseExpr = object->express(scope);
        if (!baseExpr) {
            console.reportError(Console::SEMANTIC_ERROR, "Failed to evaluate base expression for member access", getSpan());
            return nullptr;
        }
        baseTypeName = extractTypeName(unwrapNullableType(baseExpr->getType()));
        if (auto named = std::dynamic_pointer_cast<NamedStatement>(object)) {
            resolvedObjectName = named->getName();
        }
    }
    
    if (!baseExpr) {
        return nullptr;
    }

    // `obj.field` / `this.field` where `field` is a static field of obj's class (or of a base): the instance is only
    // a spelling of the class, so it reads or writes the same hidden global as `Class.field`.
    if (!isMethodCall() && arguments.empty() && !baseTypeName.empty() &&
        std::dynamic_pointer_cast<ClassExpression>(scope->get(baseTypeName))) {
        std::string fieldOwner;
        std::string cur = baseTypeName;
        for (int depth = 0; depth < 64 && !cur.empty(); ++depth) {
            if (isStaticClassMember(cur, memberName) && scope->get(cur + "." + memberName)) { fieldOwner = cur; break; }
            auto b = getBaseClassType(scope, cur);
            cur = b ? b->name : std::string();
        }
        if (!fieldOwner.empty()) {
            const std::string full = fieldOwner + "." + memberName;
            if (!checkClassMemberAccess(scope, fieldOwner, memberName, getSpan())) return nullptr;
            if (assignmentValue) {
                std::shared_ptr<Type> existingType;
                if (auto existing = scope->get(full)) existingType = existing->getType();
                auto assign = std::make_shared<AssignVariable>(full, existingType, assignmentValue, /*isReassign=*/true);
                assign->setSpan(this->getSpan());
                return assign->express(scope);
            }
            auto fieldGet = std::make_shared<GetVariable>(full);
            fieldGet->setSpan(this->getSpan());
            auto fieldResult = fieldGet->express(scope);
            if (fieldResult && fieldResult->getType()) this->type = fieldResult->getType();
            return fieldResult;
        }
    }

    // `T?` intrinsics: `.value` and `.valueOr(d)`. These must be handled before the struct-field and
    // method paths below, which unwrap to T and would look up "<null>.value" / "<null>.valueOr".
    if (auto nullable = std::dynamic_pointer_cast<NullableType>(baseExpr->getType())) {
        if (memberName == "value" && !isMethodCall() && arguments.empty() && !assignmentValue) {
            if (SafeRegions::linting(getSpan())) {
                const std::string name = NullCheckLint::uncheckedValue(getSpan().start.filePath, getSpan().start.line);
                if (!name.empty()) {
                    // Underline exactly `name.value`.
                    FileSpan at = getSpan();
                    std::ifstream source(at.start.filePath);
                    std::string line;
                    for (size_t n = 0; n < at.start.line && std::getline(source, line); ++n) {}
                    const size_t found = line.find(name + ".value");
                    if (found != std::string::npos) {
                        at.start.col = found + 1;
                        at.end.line = at.start.line;
                        at.end.col = found + name.size() + 2;   // where the last token, `value`, begins
                    }
                    console.reportSafety(SafeRegions::contains(getSpan()),
                        "'" + name + ".value' is used without a null check; it reads as 0 when empty",
                        "Check `" + name + " != null` first, or use `" + name + ".valueOr(...)`", at);
                }
            }
            auto valueExpr = std::make_shared<NullableValueExpression>(baseExpr, nullable->innerType);
            valueExpr->setSpan(getSpan());
            this->type = nullable->innerType;
            return valueExpr;
        }
        if (memberName == "valueOr" && arguments.size() == 1 && !assignmentValue) {
            auto fallback = arguments[0]->express(scope);
            if (!fallback) return nullptr;
            auto orExpr = std::make_shared<NullableValueOrExpression>(baseExpr, fallback, nullable->innerType);
            orExpr->setSpan(getSpan());
            this->type = nullable->innerType;
            return orExpr;
        }
    }
    
    DEBUG_LOG("Base type name: " + baseTypeName + " (from '" +
              (baseExpr->getType() ? baseExpr->getType()->toString() : std::string("<no type>")) + "')");

    if (isMethodCall() || !arguments.empty()) {
        DEBUG_LOG("[MemberAccess] Detected method call: " + baseTypeName + "." + memberName);
        
        // Look for method with mangled name: TypeName.methodName
        std::string methodName = baseTypeName + "." + memberName;
        auto method = scope->get(methodName);
        
        if (!method) {
            // Check for overloaded methods
            auto overloads = scope->getOverloads(methodName);
            if (!overloads.empty()) {
                DEBUG_LOG("[MemberAccess] Found overloaded methods for: " + methodName);
                method = overloads[0]; // Use first overload for now
            }
        }

        // A struct with the same name as its module (`Rot2` in Rot2.oms) registers its methods as "Rot2.<method>",
        // but the type name can arrive module-qualified and doubled ("Rot2.Rot2"), which then finds nothing. Retry
        // once with the trailing duplicate collapsed ("A.A" or "X.A.A" -> "A" / "X.A").
        if (!method) {
            const size_t dot = baseTypeName.rfind('.');
            if (dot != std::string::npos) {
                const std::string head = baseTypeName.substr(0, dot);
                const std::string last = baseTypeName.substr(dot + 1);
                const size_t hdot = head.rfind('.');
                const std::string headLast = hdot == std::string::npos ? head : head.substr(hdot + 1);
                if (!last.empty() && headLast == last) {
                    const std::string collapsed = head + "." + memberName;
                    auto alt = scope->get(collapsed);
                    if (!alt) {
                        auto altOverloads = scope->getOverloads(collapsed);
                        if (!altOverloads.empty()) alt = altOverloads[0];
                    }
                    if (alt) {
                        DEBUG_LOG("[MemberAccess] Same-named type: " + methodName + " -> " + collapsed);
                        method = alt;
                        methodName = collapsed;
                    }
                }
            }
        }

        // Step 2: a method that is not declared on this class may be inherited. The nearest base that declares it
        // wins; `this` is the same address (the base is embedded at element 0), typed as the base pointer.
        std::string methodOwner = baseTypeName;
        if (!method) {
            const std::string owner = findMethodOwnerInBases(scope, baseTypeName, memberName);
            if (!owner.empty()) {
                const std::string inheritedName = owner + "." + memberName;
                auto inherited = scope->get(inheritedName);
                if (!inherited) {
                    auto inheritedOverloads = scope->getOverloads(inheritedName);
                    if (!inheritedOverloads.empty()) inherited = inheritedOverloads[0];
                }
                if (inherited) {
                    method = inherited;
                    methodName = inheritedName;
                    methodOwner = owner;
                }
            }
        }

        // Step 5: access check on the class that declares the method (module aliases are not registered: allowed).
        if (method && !checkClassMemberAccess(scope, methodOwner, memberName, getSpan())) {
            return nullptr;
        }

        // Module alias call, e.g. `CMath.fabs(x)` with `module CMath = import "...";`.
        // The alias is not a value, so it has no type to mangle the method name from
        // (that is where "<null>.fabs" came from) and there is no 'this' argument.
        // Only alias-qualified names are tried: falling back to the bare name could
        // resolve to a wrapper of the same name (Math.oms abs -> abs) and recurse forever.
        std::string moduleCallName;
        if (!method) {
            std::string aliasName = resolvedObjectName.empty() ? objectName : resolvedObjectName;
            std::vector<std::string> candidates;
            if (!aliasName.empty()) {
                candidates.push_back(aliasName + "." + memberName);
                std::string qualifiedName;
                for (const auto& context : accessContext) {
                    if (!qualifiedName.empty()) qualifiedName += ".";
                    qualifiedName += context;
                    candidates.push_back(qualifiedName + "." + aliasName + "." + memberName);
                }
            }
            for (const auto& candidate : candidates) {
                DEBUG_LOG("[MemberAccess] Trying module-qualified name: " + candidate);
                auto found = scope->get(candidate);
                if (!found) {
                    auto moduleOverloads = scope->getOverloads(candidate);
                    if (!moduleOverloads.empty()) found = moduleOverloads[0];
                }
                if (found) {
                    method = found;
                    moduleCallName = candidate;
                    break;
                }
            }
            // `M.Pair<int>(3, 4)` arrives as member "Pair_int": an instance of a generic class template of module M.
            // None of the candidates above exists until the instance is created, so create it and look again.
            if (!method) {
                std::string classInstance;   // e.g. "M.Pair_i32"
                if (GenericInstantiator::ensureClassInstanceByCallee(memberName, classInstance)) {
                    std::vector<std::string> instanceCandidates = { classInstance };
                    const std::string aliasForInstance = resolvedObjectName.empty() ? objectName : resolvedObjectName;
                    if (!aliasForInstance.empty()) instanceCandidates.push_back(aliasForInstance + "." + classInstance);
                    for (const auto& candidate : instanceCandidates) {
                        DEBUG_LOG("[MemberAccess] Trying generic instance name: " + candidate);
                        auto found = scope->get(candidate);
                        if (!found) {
                            auto moduleOverloads = scope->getOverloads(candidate);
                            if (!moduleOverloads.empty()) found = moduleOverloads[0];
                        }
                        if (found) {
                            method = found;
                            moduleCallName = candidate;
                            break;
                        }
                    }
                }
            }
        }

        // `OGL.glGenBuffers(1, &id)`: a call through a module-level function-pointer variable. It is stored
        // under its bare name, which is exactly how code inside the module calls it.
        if (!method) {
            std::string aliasName = resolvedObjectName.empty() ? objectName : resolvedObjectName;
            auto owner = findModuleWithMember(scope, aliasName, accessContext, memberName);
            const std::string variableName = owner ? moduleVariableName(owner, memberName) : std::string();
            if (owner && scope->get(variableName)) {
                auto variableCall = std::make_shared<Call>(variableName, arguments);
                variableCall->setSpan(this->getSpan());
                auto result = variableCall->express(scope);
                if (result && result->getType()) this->type = result->getType();
                return result;
            }
        }

        if (!method) {
            auto userType = std::dynamic_pointer_cast<UserDefinedType>(scope->getType(baseTypeName));
            if (userType) {
                for (int i = 0; i < (int)userType->paramTypes.size(); ++i) {
                    if (userType->paramTypes[i]->getParameterName() != memberName) continue;

                    auto fieldType = userType->paramTypes[i];
                    std::shared_ptr<Type> fnType = fieldType;
                    if (fieldType->isPointer() && fieldType->getPointeeType() &&
                        fieldType->getPointeeType()->isFunction()) {
                        fnType = fieldType->getPointeeType();
                    }
                    if (!fnType || !fnType->isFunction()) continue;

                    // Express `this.<field>` as a MemberAccessExpression getter.
                    // A function-typed field is stored as a pointer (llvm::FunctionType is unsized), so the getter must
                    // load a pointer. Typing the access as the bare function type made codegen load a function type,
                    // which aborts the engine (exit 0x80000003). The call below still uses fnType for the signature.
                    std::shared_ptr<Type> loadType = fieldType;
                    if (fieldType->isFunction()) loadType = Type::createPointerType(fieldType);
                    auto fieldAccess = std::make_shared<MemberAccessExpression>(
                        baseExpr, baseTypeName, resolvedObjectName, memberName,
                        i, loadType, nullptr);
                    fieldAccess->type = loadType;
                    fieldAccess->setSpan(this->getSpan());

                    // Express each argument.
                    std::vector<std::shared_ptr<Expression>> argExprs;
                    argExprs.reserve(arguments.size());
                    for (auto& a : arguments) {
                        auto e = a->express(scope);
                        if (!e) return nullptr;
                        argExprs.push_back(e);
                    }

                    // Build the call-through-pointer CallExpression (Fix 4 ctor).
                    auto callExpr = std::make_shared<CallExpression>(
                        fieldAccess, argExprs,
                        std::dynamic_pointer_cast<FunctionType>(fnType));
                    callExpr->setSpan(this->getSpan());
                    return callExpr;
                }
            }
        }
        
        if (method) {
            DEBUG_LOG("[MemberAccess] Found method: " + methodName);

            if (!moduleCallName.empty()) {
                auto moduleCall = std::make_shared<Call>(moduleCallName, arguments);
                moduleCall->setSpan(this->getSpan());
                auto result = moduleCall->express(scope);
                if (result && result->getType()) {
                    this->type = result->getType();   // ← NEW
                }
                return result;
            }
            
            // Create the 'this' argument for the method call
            std::shared_ptr<Statement> thisArgument;
            
            if (object) {
                // For nested access like this.position.log(), use the object directly
                // Don't create a MemberAccess with the method name - methods aren't data members!
                thisArgument = object;
            } else {
                // Simple case: just use the object name
                auto getVar = std::make_shared<GetVariable>(objectName);
                getVar->setSpan(this->getSpan());
                thisArgument = getVar;
            }
            
            // Prefer the 'this' pointer type declared by the resolved method's own signature,
            // so the argument and parameter share the same type object (no fresh
            // createPointerType per evaluation).
            std::shared_ptr<Type> thisPtrType;
            if (auto funcExpr = std::dynamic_pointer_cast<FunctionExpression>(method)) {
                auto sigParams = funcExpr->getParameters();
                if (!sigParams.empty()) {
                    if (auto first = std::dynamic_pointer_cast<FunctionInputExpression>(sigParams[0])) {
                        auto sigType = first->getType();
                        if (sigType && sigType->isPointer() &&
                            (extractTypeName(sigType) == baseTypeName || extractTypeName(sigType) == methodOwner)) {
                            thisPtrType = sigType;
                        }
                    }
                }
            }

            std::shared_ptr<Statement> thisRef;
            auto baseType = unwrapNullableType(baseExpr->getType());
            if (baseType && baseType->isPointer()) {
                // The base is already a pointer (e.g. 'this' inside a method): pass it as-is
                // instead of taking the address of a pointer (which gave '* * T').
                thisRef = thisArgument;
            } else {
                auto ref = std::make_shared<ReferenceTo>(thisArgument);
                ref->setType(thisPtrType ? thisPtrType : Type::createPointerType(baseType));
                ref->setRootType(ref->getType());
                thisRef = ref;
            }
            // Without a span, downstream diagnostics print u64(-1):u64(-1)
            thisRef->setSpan(this->getSpan());
            
            // Insert the object reference as the first argument
            std::vector<std::shared_ptr<Statement>> methodArgs;
            methodArgs.push_back(thisRef);
            
            // Add the original arguments
            methodArgs.insert(methodArgs.end(), arguments.begin(), arguments.end());
            
            DEBUG_LOG("[MemberAccess] Creating method call with " + std::to_string(methodArgs.size()) + 
                    " arguments, first arg (this): " + thisRef->toString() + 
                    " of type: " + (thisPtrType ? thisPtrType->toString() : baseType->toString()));
            
            // Create a Call statement to handle the method call properly
            // IMPORTANT: Don't set access context on the method call to avoid contextual name building
            auto methodCall = std::make_shared<Call>(methodName, methodArgs);
            // methodCall->setAccessContext(accessContext); // Remove this line!
            methodCall->setSpan(this->getSpan());
            // `super.f()` (receiver `this.__base`) must not dispatch virtually, or it would reach the override again.
            if (auto recv = std::dynamic_pointer_cast<MemberAccess>(object)) {
                methodCall->staticDispatch = recv->memberName == "__base";
            }
            
            auto result = methodCall->express(scope);
            if (result && result->getType()) {
                this->type = result->getType();       // ← NEW
            }
            return result;
        } else {
            const size_t dot = methodName.rfind('.');
            const std::string owner = methodName.substr(0, dot), wanted = methodName.substr(dot + 1);
            std::vector<std::string> members = scope->overloadNamesAfter(owner + ".");
            if (auto userType = std::dynamic_pointer_cast<UserDefinedType>(scope->getType(owner))) {
                for (const auto& field : userType->paramTypes) members.push_back(field->getParameterName());
            }
            console.reportError(Console::SEMANTIC_ERROR,
                                "Method '" + methodName + "' not found in scope." + didYouMean(wanted, members), getSpan());
            return nullptr;
        }
    }

    // `Alias.NAME` on a module alias: read or reassign the module-level variable.
    {
        std::string aliasName = resolvedObjectName.empty() ? objectName : resolvedObjectName;
        auto owner = findModuleWithMember(scope, aliasName, accessContext, memberName);
        const std::string variableName = owner ? moduleVariableName(owner, memberName) : std::string();
        if (owner && scope->get(variableName)) {
            if (assignmentValue) {
                // A module's own code can assign to its own module-level variables.
                // `extendContextOf` rewrites a bare `rules = r` inside the module's
                // functions to `CSS.rules = r`, which lands here — that's intra-module
                // access, not "from outside". Detect it via the access context and
                // route to a normal reassignment of the bare variable (which is how
                // the module-level variable was actually registered, see
                // CreateModule::reinterprateStatement).
                bool insideModule = false;
                for (const auto& ctx : accessContext) {
                    if (ctx == aliasName) { insideModule = true; break; }
                }
                if (!insideModule) {
                    console.reportError(Console::SEMANTIC_ERROR,
                        "Assigning to module variable '" + aliasName + "." + memberName +
                        "' from outside the module is not supported.",
                        getSpan());
                    return nullptr;
                }

                // Use the type the module variable was registered with; the
                // constructor stores it via setType(), and AssignVariable::express
                // needs it to check compatibility with the RHS.
                std::shared_ptr<Type> existingType;
                if (auto existing = scope->get(variableName)) {
                    existingType = existing->getType();
                }

                // isReassign=true: this is an assignment to an existing variable,
                // not a fresh `let`/`const` declaration.
                auto assign = std::make_shared<AssignVariable>(
                    variableName, existingType, assignmentValue, /*isReassign=*/true);
                assign->setSpan(this->getSpan());
                return assign->express(scope);
            }

            auto variableGet = std::make_shared<GetVariable>(variableName);
            variableGet->setSpan(this->getSpan());
            auto result = variableGet->express(scope);
            if (result && result->getType()) this->type = result->getType();
            return result;
        }
    }

    // `Alias.fn` used as a value (`apply(M.fn)`, `let f = M.fn;`): a module function that is not called.
    // The alias has no type, so the data-member path below fails with "Type '<null>' is not a user-defined
    // type" (BUG-013). Resolve it the way the call path does (alias-qualified names) and express the
    // function name as a value.
    if (!assignmentValue && arguments.empty() && !isMethodCall() && baseExpr &&
        (!baseExpr->getType() || baseTypeName == "<null>")) {   // module alias type is Invalid, not null (BUG-013)
        std::string aliasName = resolvedObjectName.empty() ? objectName : resolvedObjectName;
        std::vector<std::string> candidates;
        if (!aliasName.empty()) {
            candidates.push_back(aliasName + "." + memberName);
            std::string qualifiedName;
            for (const auto& context : accessContext) {
                if (!qualifiedName.empty()) qualifiedName += ".";
                qualifiedName += context;
                candidates.push_back(qualifiedName + "." + aliasName + "." + memberName);
            }
        }
        for (const auto& candidate : candidates) {
            if (!scope->get(candidate) && scope->getOverloads(candidate).empty()) continue;
            auto fnValue = std::make_shared<GetVariable>(candidate);
            fnValue->setSpan(this->getSpan());
            auto result = fnValue->express(scope);
            if (result) {
                if (result->getType()) this->type = result->getType();
                return result;
            }
        }
    }

    // Original member access logic for data members
    // Get user-defined type
    auto userType = getUserDefinedType(scope, baseTypeName);
    if (!userType) {
        return nullptr;
    }
    
    // Find member and set type. A field that is not declared on this class may be inherited: walk the base chain
    // and reach it through the embedded base (`d.n` is `d.__base.n`, one hop per level), reusing the ordinary
    // nested-field codegen.
    auto probeField = [](const std::shared_ptr<UserDefinedType>& t, const std::string& field) -> int {
        for (int i = 0; i < (int)t->paramTypes.size(); ++i) {
            if (t->paramTypes[i] && t->paramTypes[i]->getParameterName() == field) return i;
        }
        return -1;
    };

    std::shared_ptr<Expression> accessBase = baseExpr;
    std::string accessBaseTypeName = baseTypeName;
    // A field declared `x: Math.Real` is typed with the alias placeholder; the access must yield the scalar.
    auto fieldTypeOf = [&](const std::shared_ptr<Type>& t) {
        auto followed = t;
        resolveAliasType(followed, scope);
        return followed;
    };
    int memberIndex = probeField(userType, memberName);
    if (memberIndex >= 0) {
        setType(fieldTypeOf(userType->paramTypes[memberIndex]));   // findMemberIndex did this for a direct member
    }
    if (memberIndex < 0) {
        std::shared_ptr<UserDefinedType> current = userType;
        for (int depth = 0; depth < 64; ++depth) {   // the bound only guards against a corrupt cyclic chain
            auto base = getBaseClassType(scope, current->name);
            if (!base) break;
            const int hopIndex = probeField(current, kClassBaseField);
            if (hopIndex < 0) break;
            auto hopType = current->paramTypes[hopIndex];
            auto hop = std::make_shared<MemberAccessExpression>(
                accessBase, accessBaseTypeName, resolvedObjectName, kClassBaseField,
                hopIndex, hopType, nullptr
            );
            hop->type = hopType;
            hop->setSpan(this->getSpan());
            accessBase = hop;
            accessBaseTypeName = base->name;
            current = base;
            const int found = probeField(current, memberName);
            if (found >= 0) {
                memberIndex = found;
                setType(fieldTypeOf(current->paramTypes[found]));   // what findMemberIndex does for a direct member
                break;
            }
        }
    }
    // Step 5: the field was found (directly or through the base chain); accessBaseTypeName is the class that declares it.
    if (memberIndex >= 0 && !checkClassMemberAccess(scope, accessBaseTypeName, memberName, getSpan())) {
        return nullptr;
    }
    if (memberIndex < 0) {
        accessBase = baseExpr;                 // report against the type that was named, with its member list
        accessBaseTypeName = baseTypeName;
        memberIndex = findMemberIndex(userType);
        if (memberIndex >= 0) setType(fieldTypeOf(userType->paramTypes[memberIndex]));   // follow an alias-typed field
    }
    if (memberIndex == -1) {
        return nullptr;
    }
    
    // Handle assignment if present
    auto assignmentExpr = processAssignment(scope);
    if (assignmentValue && !assignmentExpr) {
        return nullptr;
    }
    
    // Create final expression
    auto result = std::make_shared<MemberAccessExpression>(
        accessBase, accessBaseTypeName, resolvedObjectName, memberName, 
        memberIndex, type, assignmentExpr
    );
    result->type = type;
    result->setSpan(this->getSpan());
    return result;
}

std::string MemberAccess::toString() const {
    std::string base = object ? "ObjectMember(" + object->toString() + ")" : objectName;
    base += "." + memberName;

    if (isCall) {
        std::string argsStr = "(";
        for (size_t i = 0; i < arguments.size(); ++i) {
            argsStr += arguments[i] ? arguments[i]->toString() : "null";
            if (i + 1 < arguments.size()) argsStr += ", ";
        }
        argsStr += ")";
        return "Call: " + base + argsStr;
    } else if (isSetter()) {
        return "Set: " + base + " = " + (assignmentValue ? assignmentValue->toString() : "null");
    } else {
        return "Get: " + base;
    }
}

std::string MemberAccess::formatError(const std::string& msg) const {
    return "Error in '" + toString() + "'.\n" + msg;
}

// Private helper method implementations
void MemberAccess::validateAccessChain(SymbolTableType scope) {
    if (accessContext.empty()) return;
    
    std::string prefix = accessContext[0];
    for (size_t i = 0; i + 1 < accessContext.size(); ++i) {
        const std::string& baseName = accessContext[i];
        const std::string& memberName = accessContext[i + 1];

        // `this` is the implicit receiver of a method/constructor, not a member of the class: looking it up
        // in ClassExpression::members always failed ("Member 'this' not found in class 'C'") and the
        // compiler then crashed on the null result (BUG-015). Access to the class's own members is allowed.
        if (memberName == "this" || baseName == "this") continue;

        // A module alias (`module Console = import ...;`) used inside a class body is not a member of the class:
        // `Console.println(...)` in a method/destructor of `A` put "Console" after "A" in the access context and
        // validateAccessiblity then reported "Member 'Console' not found in class 'A'".
        if (std::dynamic_pointer_cast<ModuleExpression>(scope->get(memberName)) ||
            std::dynamic_pointer_cast<ModuleExpression>(scope->get(baseName + "." + memberName))) continue;

        // The context of a statement in a method body starts with the class name, so the next entry is often not a
        // member at all but a local, parameter or global (`ds.append(...)` gave "Member 'ds' not found in class
        // 'C'"). Only declared members are checked here; a real `C.missing` is still reported when express()
        // resolves it.
        if (auto cls = std::dynamic_pointer_cast<ClassExpression>(scope->get(baseName))) {
            bool declared = false;
            for (const auto& m : cls->members) {
                if (m->getName() == memberName) { declared = true; break; }
            }
            if (!declared) continue;
        }

        // `M.Pair<int>(3, 4)` reaches here as the member `Pair_int` of module `M`, before anything has created that
        // instance of the generic class: create it on demand (the same step a bare `Pair<int>(...)` call takes).
        if (!scope->get(baseName + "." + memberName)) {
            std::string instance;
            if (GenericInstantiator::ensureClassInstanceByCallee(baseName + "." + memberName, instance)) continue;
        }

        DEBUG_LOG("Validating access for '" + memberName + "' in '" + baseName + "'.");
        validateAccessiblity(baseName, memberName, scope);
    }
}

std::tuple<std::shared_ptr<Expression>, std::string, std::string> 
MemberAccess::resolveBaseExpression(SymbolTableType scope) {
    DEBUG_LOG("The object is " + (object ? object->toString() : "null"));
    
    if (!object) {
        return resolveVariableBase(scope, objectName);
    }
    
    if (auto getter = std::dynamic_pointer_cast<GetVariable>(object)) {
        return resolveVariableBase(scope, getter->getName());
    }
    
    if (auto memberAcc = std::dynamic_pointer_cast<MemberAccess>(object)) {
        return resolveChainedAccess(scope, memberAcc);
    }
    
    // General expression case
    auto baseExpr = object->express(scope);
    if (!baseExpr) {
        console.reportError(Console::SEMANTIC_ERROR, "Failed to evaluate base expression for member access", getSpan());
        return {nullptr, "", ""};
    }
    
    auto baseTypeName = extractTypeName(baseExpr->getType());
    return {baseExpr, baseTypeName, ""};
}

std::tuple<std::shared_ptr<Expression>, std::string, std::string>
MemberAccess::resolveVariableBase(SymbolTableType scope, const std::string& varName) {
    auto [expr, resolvedName] = findVariableInScope(scope, varName);
    if (!expr) {
        console.reportError(Console::SEMANTIC_ERROR, "Variable '" + varName + "' not found in current or contextual scope", getSpan());
        return {nullptr, "", ""};
    }
    
    auto baseTypeName = extractTypeName(expr->getType());
    auto baseExpr = std::make_shared<VariableAccessExpression>(scope->resolveName(resolvedName), expr->getType());
    
    DEBUG_LOG("Resolved variable '" + varName + "' as type '" + baseTypeName + "'");
    return {baseExpr, baseTypeName, resolvedName};
}

std::tuple<std::shared_ptr<Expression>, std::string, std::string>
MemberAccess::resolveChainedAccess(SymbolTableType scope, std::shared_ptr<MemberAccess> memberAcc) {
    auto baseExpr = memberAcc->express(scope);
    if (!baseExpr) {
        console.reportError(Console::SEMANTIC_ERROR, "Failed to evaluate chained member access base expression", getSpan());
        return {nullptr, "", ""};
    }
    
    auto baseTypeName = extractTypeName(baseExpr->getType());
    auto resolvedName = memberAcc->getName();
    
    DEBUG_LOG("Chained access resolved to type '" + baseTypeName + "'");
    return {baseExpr, baseTypeName, resolvedName};
}

std::pair<std::shared_ptr<Expression>, std::string>
MemberAccess::findVariableInScope(SymbolTableType scope, const std::string& varName) {
    // Try direct lookup first
    if (auto expr = scope->get(varName)) {
        return {expr, varName};
    }
    
    // Try contextual lookups
    std::string qualifiedName;
    for (const auto& context : accessContext) {
        if (!qualifiedName.empty()) qualifiedName += ".";
        qualifiedName += context;
        
        std::string fullName = qualifiedName + "." + varName;
        if (auto expr = scope->get(fullName)) {
            DEBUG_LOG("[MemberAccess] Found contextual name: " + fullName);
            return {expr, fullName};
        }
    }
    
    return {nullptr, ""};
}

std::string MemberAccess::extractTypeName(std::shared_ptr<Type> type) {
    // `o: Buf&` names the same struct as its referent: look through references first.
    while (type && type->isReference()) type = type->getReferencedType();
    if (!type) return "<null>";

    auto pointee = type->getBasePointeeType();

    // NEW: on-demand instantiation. When the base expression's type is a
    // generic instance (Iter<i32>, MapIter<i64,f64>, ...) that no code path
    // has materialized yet, create it now. Otherwise getUserDefinedType
    // will fail to find "Iter_i32" in scope because it was never added.
    auto ensureIfGeneric = [](std::shared_ptr<Type> t) {
        if (auto udt = std::dynamic_pointer_cast<UserDefinedType>(t)) {
            if (!udt->templateName.empty() && !udt->typeArgs.empty()
                && GenericInstantiator::hasTemplate(udt->templateName)) {
                GenericInstantiator::ensureInstance(udt);
            }
        }
    };

    if (auto udt = std::dynamic_pointer_cast<UserDefinedType>(type)) {
        ensureIfGeneric(type);
        DEBUG_LOG("Direct type: " + udt->toString());
        return canonicalTypeName(udt->name);
    }

    if (auto udt = std::dynamic_pointer_cast<UserDefinedType>(pointee)) {
        ensureIfGeneric(pointee);
        DEBUG_LOG("Pointee type: " + udt->toString());
        return canonicalTypeName(udt->name);
    }

    if (pointee) {
        DEBUG_LOG("Fallback pointee: " + pointee->kindName());
        return pointee->getName();
    }

    return "<null>";
}

std::shared_ptr<UserDefinedType> 
MemberAccess::getUserDefinedType(SymbolTableType scope, const std::string& typeName) {
    auto userType = std::dynamic_pointer_cast<UserDefinedType>(scope->getType(typeName));
    // `Quat.Quat` for `module Quat = import "Quat.oms"` whose struct is also called `Quat`: only the bare struct name
    // was registered (no `Alias.Type` name is created when alias == module name). Try progressively shorter
    // qualified suffixes and register the qualified name so later lookups find it directly.
    if (!userType && !scope->getType(typeName)) {
        for (size_t dot = typeName.find('.'); dot != std::string::npos && !userType; dot = typeName.find('.', dot + 1)) {
            const std::string suffix = typeName.substr(dot + 1);
            if (suffix.empty()) continue;
            userType = std::dynamic_pointer_cast<UserDefinedType>(scope->getType(suffix));
            if (userType) {
                DEBUG_LOG("[MemberAccess] '" + typeName + "' resolved through its unqualified name '" + suffix + "'");
                scope->addType(typeName, userType, true);
            }
        }
    }
    if (!userType) {
        if (auto type = scope->getType(typeName)) {
            DEBUG_LOG("Found type but not UDT: " + type->toString());
        } else {
            DEBUG_LOG("No type definition found for: " + typeName);
        }
        console.reportError(Console::TYPE_ERROR, "Type '" + typeName + "' is not a user-defined type.", getSpan());
    }
    return userType;
}

int MemberAccess::findMemberIndex(std::shared_ptr<UserDefinedType> userType) {
    for (int i = 0; i < userType->paramTypes.size(); ++i) {
        if (userType->paramTypes[i]->getParameterName() == memberName) {
            setType(userType->paramTypes[i]);
            return i;
        }
    }
    
    std::string available;
    std::vector<std::string> names;
    for (size_t i = 0; i < userType->paramTypes.size(); ++i) {
        if (userType->paramTypes[i]->getParameterName() == kClassBaseField) continue;   // internal: the embedded base
        names.push_back(userType->paramTypes[i]->getParameterName());
        available += "[" + std::to_string(i) + "] '" +
                     userType->paramTypes[i]->getParameterName() + "' ";
    }
    console.reportError(Console::TYPE_ERROR, "Type '" + userType->name + "' has no member '" + memberName +
                  "'." + didYouMean(memberName, names) + " Members: " + available, getSpan());
    return -1;
}

std::shared_ptr<Expression> 
MemberAccess::processAssignment(SymbolTableType scope) {
    if (!assignmentValue) {
        return nullptr;
    }
    
    extendContextOf(assignmentValue);
    
    if (auto constructor = std::dynamic_pointer_cast<ObjectConstructorStatement>(assignmentValue)) {
        constructor->setInstanceName(getName());
    }
    
    auto assignmentExpr = assignmentValue->express(scope);
    if (!assignmentExpr) {
        console.reportError(Console::SEMANTIC_ERROR, "Failed to evaluate assignment expression", getSpan());
    }
    
    return assignmentExpr;
}

} // namespace Omogiscript