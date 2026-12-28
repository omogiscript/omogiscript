// include/omogiscript/PkgCli.h
#pragma once

namespace Omogiscript {

// `os pkg <command> ...` (argv[1] == "pkg"). Returns the process exit code: 0 ok, 1 failure, 2 bad usage.
// Commands: init, add, remove, tree, install. Plain C++ (std::filesystem): no .oms code, no network.
int runPkgCli(int argc, char* argv[]);
// `oms lib add <name>...`: installs native C/C++ libraries with vcpkg.
int runLibCli(int argc, char* argv[]);

} // namespace Omogiscript