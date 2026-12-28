#pragma once
// Builds extern "C" wrappers for C++ free functions: reference parameters and returns become pointers,
// inline functions get a symbol, and exceptions stop at the boundary.

#include <omogiscript/extern/CHeaderParser.h>

#include <string>
#include <vector>

namespace Omogiscript {
namespace extern_support {

struct WrapperRequest {
    std::string              header;       // full path of the parsed header
    std::string              compiler;     // C++ compiler to use; empty: clang++, g++ or c++ on PATH
    std::vector<std::string> includeDirs;
    std::vector<std::pair<std::string, std::string>> defines;
    std::vector<std::string> libraries;    // the extern block's own libraries
    std::vector<std::string> searchLibraries;   // library files to try when the named ones are not enough
    std::string              outDir;
};

struct WrapperResult {
    CHeaderResult functions;   // wrapped functions only, ready for OsEmitter
    std::string   library;     // built shared library
    std::string   error;       // why nothing was built (empty when there was nothing to wrap)
    std::vector<std::string> skipped;   // functions whose wrapper did not compile or link
    std::string   log;         // compiler output for the skipped ones
};

// On success the wrapped functions are removed from `parsed`. On failure `parsed` is left as it was.
WrapperResult buildWrappers(CHeaderResult& parsed, const WrapperRequest& request);

} // namespace extern_support
} // namespace Omogiscript
