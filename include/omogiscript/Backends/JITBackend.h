#pragma once
#include <omogiscript/omogiscript_pch.h>
#include <omogiscript/Backends/Backend.h>

namespace Omogiscript {
class JITBackend : public Backend {
public:
    virtual ~JITBackend() = default;
};

class DummyJITBackend : public JITBackend {
public:
    void initialize() override {
        // No-op
    }

    void execute(const std::vector<std::shared_ptr<Statement>>& statements, const Config& config) override {
        std::cout << "[DummyJIT] Simulating execution of " << statements.size() << " statements.\n";
    }
};

} // namespace Omogiscript
