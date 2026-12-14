#include <omogiscript/Statements/Statement.h>
#include <omogiscript/Statements/EntityStatements.h>
#include <omogiscript/Statements/LiteralStatements.h>
#include <omogiscript/Statements/ExpressionStatements.h>

#include <omogiscript/Core/Core.h>
#include <omogiscript/Core/utils.h>
#include <omogiscript/Frontend/Parser.h>
#include <omogiscript/Frontend/Tokens.h>
#include <omogiscript/omogiscript_pch.h>
#include <omogiscript/Statements/Statement.h>
#include <omogiscript/Semantic/Symboltable.h>

namespace Omogiscript {

std::shared_ptr<Statement> Parser::parseEnum() {
    Token startToken = currentToken;
    eat(TokenTypes::Enum);
    
    bool hasLookup = false;
    bool isEnumClass = false;

    if (currentToken.getType() == TokenTypes::Class) {
        eat(TokenTypes::Class);
        isEnumClass = true;
    }
    
    std::string enumName = currentToken.getValue();
    eat(TokenTypes::Identifier);
    
    if (currentToken.getType() == TokenTypes::LeftParen) {
        eat(TokenTypes::LeftParen);
        if (currentToken.getValue() == "lookup") {
            hasLookup = true;
            eat(TokenTypes::Identifier);
        }
        eat(TokenTypes::RightParen);
    }

    std::vector<std::shared_ptr<EnumValue>> values;
    
    eat(TokenTypes::LeftBrace);
    int currentIndex = 0;
    
    while (currentToken.getType() != TokenTypes::RightBrace) {
        if (currentToken.getType() == TokenTypes::Comma) {
            eat(TokenTypes::Comma);
        }

        if (currentToken.getType() == TokenTypes::Identifier) {
            std::string valueName = currentToken.getValue();
            eat(TokenTypes::Identifier);

            int assignedIndex = currentIndex;
            
            if (currentToken.getType() == TokenTypes::Assign) {
                eat(TokenTypes::Assign);
                std::shared_ptr<Statement> valueExpr = parseExpression();
                
                if (auto intLiteral = std::dynamic_pointer_cast<IntegerLiteral>(valueExpr)) {
                    assignedIndex = intLiteral->getValue();
                } else {
                    console.reportError(Console::SYNTAX_ERROR, "Enum values must be compile-time integers", FileSpan{});
                }
            }

            values.push_back(std::make_shared<EnumValue>(valueName, assignedIndex));
            currentIndex = assignedIndex + 1;
        } else if (currentToken.getType() != TokenTypes::RightBrace) {
            // Anything else used to loop forever here.
            console.reportError(Console::SYNTAX_ERROR,
                "Expected an enumerator name, ',' or '}' in enum '" + enumName + "', found '" + currentToken.getValue() + "'",
                FileSpan{});
            break;
        }
    }

    eat(TokenTypes::RightBrace);
    
    auto enumStatement = std::make_shared<EnumConstructor>(enumName, values, hasLookup, isEnumClass);
    enumStatement->setPosition(startToken, currentToken);
    return enumStatement;
}

std::shared_ptr<Statement> Parser::parseNamespace() {
    Token startToken = currentToken;
    eat(TokenTypes::Namespace);
    std::string namespaceName = currentToken.getValue();
    eat(TokenTypes::Identifier);

    // std::vector<std::shared_ptr<Statement>> body = parseBlock();
    
    // auto namespaceObj = std::make_shared<Namespace>(namespaceName, body);
    // auto objectConstructor = std::make_shared<ObjectConstructorStatement>(namespaceObj);
    // return std::make_shared<ConstantAssignment>(namespaceName, objectConstructor);
    return nullptr;
}

} // namespace Omogiscript
