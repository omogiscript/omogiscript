// AOTBackend.h
#pragma once

#include <omogiscript/Backends/Backend.h>

namespace Omogiscript {
class AOTBackend : public Backend {
public:
    virtual ~AOTBackend() = default;

    /// Emit to an object file or intermediate representation
    virtual void initialize() = 0;
    virtual void emitToFile(const Config& config) = 0;
};

} // namespace Omogiscript
