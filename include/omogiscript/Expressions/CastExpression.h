#pragma once
#include <omogiscript/Expressions/Expression.h>

namespace Omogiscript {
struct CastExpression : public Expression {
    std::shared_ptr<Expression> targetExpr;
    std::shared_ptr<Type> castTargetType;
    bool explicitCast = false;   // written as `x as T`, not added by the compiler

    CastExpression(std::shared_ptr<Expression> expr, std::shared_ptr<Type> targetType)
        : targetExpr(expr), castTargetType(targetType) {
        type = castTargetType;
    }

    std::string toString() const override {
        return "Cast<" + (castTargetType ? castTargetType->toString() : "unknown") +
               ">(" + (targetExpr ? targetExpr->toString() : "null") + ")";
    }

    std::shared_ptr<Expression> clone() const override {
        auto copy = std::make_shared<CastExpression>(
            targetExpr ? targetExpr->clone() : nullptr,
            castTargetType ? castTargetType->clone() : nullptr
        );
        copy->explicitCast = explicitCast;
        return copy;
    }
};
}