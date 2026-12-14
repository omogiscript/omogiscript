// Backend.h
#pragma once

#include <omogiscript/Statements/Statement.h>
#include <omogiscript/Driver/EngineConfigs.h>

namespace Omogiscript {
class Backend {
public:
    virtual ~Backend() = default;

    virtual void initialize() = 0;

    virtual void execute(
        const std::vector<std::shared_ptr<Statement>>& statements,
        const Config& config
    ) = 0;
};

} // namespace Omogiscript
