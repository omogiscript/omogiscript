# Building OmogiScript

**Windows installer.** You can build one with `tools/installer/build-installer.ps1` (needs Inno Setup 6). Its "Add OmogiScript to PATH" option sets up PATH for you.

To build the engine from source instead, follow [`docs/compiler/buildinstructions.md`](../compiler/buildinstructions.md). LLVM is not in the repository (`dependencies/llvm` is git-ignored), so you have to supply it. The engine is built as `oms.exe`. Add that folder to your PATH.

Check it works with `oms --version`.

**Linux and macOS.** The engine builds on x86_64 Linux with LLVM 23 ([build steps](BUILD_LINUX.md)). The browser, emulators and other programs built so far run on Linux. Not every standard library module is necessarily covered. macOS and iOS are untested.
