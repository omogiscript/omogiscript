#pragma once
#include <set>
#include <omogiscript/Statements/Statement.h>
#include <omogiscript/Target/Target_config.h>
#include <omogiscript/Statements/CallableStatement.h>
#include <omogiscript/Target/LibraryPaths.h>

namespace Omogiscript {

// Declarations made visible before the statements of a file run, so earlier code can use them.
struct HoistedDeclarations {
    std::set<const Statement*> expressed;                  // plain structs: already expressed, do not express again
    std::vector<std::shared_ptr<Expression>> expressions;  // their structs, then function signatures: generate first
    std::set<const Expression*> generated;                 // the members of `expressions`: do not generate again
};

HoistedDeclarations hoistDeclarations(const std::vector<std::shared_ptr<Statement>>& statements, SymbolTableType scope);

class FunctionDeclaration : 
public ASTCallable, 
public TypedStatement, 
public GenericHolder,
public ContextAwareStatement {
public:
    std::string mangledName;

    bool isRegistered = false;
    bool bodyCompiled = false;
    bool isIntrinsic = false;
    bool isExtern = false;
    bool isStatic = false;
    bool isMove = false;          // `move(a) function ...` (see FunctionExpression::isMove)
    std::string moveArena;
    // Unconstrained generic function (`function f<T>(...)`): express() registers it as a template
    // with GenericInstantiator and emits nothing; instances are created on first call.
    // The type parameter names are in `typeParams` (.first).
    bool isGenericTemplate = false;
    
    std::string externName;
    std::string intrinsicName;
    
    LibraryPaths libraryPaths;
    
    // Legacy support - these will delegate to libraryPaths
    std::string getStaticLibPath() const { 
        return libraryPaths.genericStatic; 
    }
    std::string getDynamicLibPath() const { 
        return libraryPaths.genericDynamic; 
    }
    void setStaticLibPath(const std::string& path) { 
        libraryPaths.genericStatic = path; 
    }
    void setDynamicLibPath(const std::string& path) { 
        libraryPaths.genericDynamic = path; 
    }
    
    std::shared_ptr<Type> returnType;
    std::vector<std::pair<std::string, std::string>> typeParams; // Generic types
    std::vector<std::shared_ptr<Statement>> parameters;
    std::shared_ptr<BlockStatement> body;
    SymbolTableType localScope;

    FunctionDeclaration(
        const std::string& functionName,
        const std::vector<std::shared_ptr<Statement>>& parameters,
        std::shared_ptr<BlockStatement> body,
        std::shared_ptr<Type> returnType_ = nullptr // Default to nullptr if return type is unknown
    ) : parameters(parameters), body(body), ASTCallable(parameters) {
        setType(returnType_); // Store the return type using `TypedStatement`
        returnType = getType();
        setName(functionName);
    }

    std::string getName() const override { return name; }
    std::shared_ptr<Statement> evaluate(SymbolTableType scope) override { return nullptr; }
    std::shared_ptr<Expression> express(SymbolTableType scope) override;
    std::string toString() const override { 
        return "Decleration Function: " + name + " returns " + ( returnType? returnType->toString() : "void"); 
    }
    std::string formatError(const std::string& msg) const override {
        return "Error in function '" + name + "'.\n" + msg;
    };
    std::string generateMangledName() const;

    void setReturnTypes();
    void setReturnTypesInStatement(
        const std::shared_ptr<Statement>& stmt, 
        std::shared_ptr<Type> returnType
    );

    void registerInScope(SymbolTableType scope);
    void compileBody(SymbolTableType scope);

    std::shared_ptr<Statement> clone() const override {
        std::vector<std::shared_ptr<Statement>> clonedParameters;
        for (const auto& param : parameters) {
            clonedParameters.push_back(param->clone());
        }

        std::shared_ptr<BlockStatement> clonedBody = body ? std::dynamic_pointer_cast<BlockStatement>(body->clone()) : nullptr;
        
        auto cloned = std::make_shared<FunctionDeclaration>(name, clonedParameters, clonedBody, returnType);
        cloned->libraryPaths = libraryPaths; // Copy library paths
        cloned->isMove = isMove;
        cloned->moveArena = moveArena;
        return cloned;
    }
};

// `x => x * 2` or `(a, b) => a + b` written as a call argument: the parameter types are not known until the callee is.
// Call::express fills in `expected`; express() then declares an ordinary anonymous function with those types.
class ASTUntypedLambda : public ASTExpression, public TypedStatement {
public:
    ASTUntypedLambda(const std::string& name, const std::vector<std::string>& paramNames,
                     std::shared_ptr<Statement> body)
        : name(name), paramNames(paramNames), body(body) {}
    std::shared_ptr<Expression> express(SymbolTableType scope) override;
    bool hasSideEffects() override { return false; }
    bool isCompileTimeEvaluatable() override { return false; }
    std::string toString() const override { return "untyped lambda " + name; }
    std::shared_ptr<Statement> clone() const override {
        auto copy = std::make_shared<ASTUntypedLambda>(name, paramNames, body->clone());
        copy->setSpan(getSpan());
        return copy;
    }
    std::string name;
    std::vector<std::string> paramNames;
    std::shared_ptr<Statement> body;   // an expression, or a block
    std::shared_ptr<FunctionType> expected;
};

} // namespace Omogiscript