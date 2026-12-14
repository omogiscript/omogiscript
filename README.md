# OmogiScript

One language, one toolchain, from a script to bare metal.

- **Script-like:** `os file.oms` runs through the JIT. No build system needed.
- **Native:** `os file.oms --make -o out.exe` builds ahead of time through LLVM.
  Targets: windows, linux, macos, android, ios, wasm, uefi.
- **C interop:** import a C or C++ header and call the library directly. The standard library is built this way over sqlite, libcurl, Vulkan, OpenGL, GLFW, OpenAL, OpenSSL, ffmpeg and others.
- **Bare metal:** freestanding UEFI apps, inline `asm`, `interrupt`/`naked` functions, `packed`, `align`, `volatile`.
- **Packages:** `os i github:user/repo` adds a library. GitHub tags are the registry.

The syntax is close to C++ and JavaScript, with C-like semantics: explicit types, pointers, manual memory with `defer`, `arena` and destructors.

> **Status: 0.0.1 preview.** The syntax is frozen (new features and fixes only, no breaking changes), but the compiler is in beta. Windows is the primary tested platform. See [Known issues](#known-issues) before depending on it.

## Hello world

```
module Console = import "standard/1/Console.oms";

function main() => int {
    Console.println("Hello, OmogiScript");
    return 0;
}
```

```
os hello.oms
```

## Install

**Windows (x64).** Build the installer with `tools/installer/build-installer.ps1` (needs Inno Setup 6). Its "Add OmogiScript to PATH" option makes the `os` command available in any terminal. A prebuilt download is planned with the v0.0.1 release.

To build the engine from source instead, follow [`docs/compiler/buildinstructions.md`](docs/compiler/buildinstructions.md). LLVM is not in the repository (`dependencies/llvm` is git-ignored), so you have to supply it. The engine is built as `Osengine.exe`; the docs call it `os`. Put `tools/installer/os.cmd` next to it and add that folder to your PATH.

Check it works with `os --version`.

**Android (arm64).** `os --target android --run file.oms` builds a debug APK, installs it with adb and starts it; `os --setup android` finds or installs the SDK and NDK pieces. The standard library has Android overlays for windows, input, threads, files, audio and OpenGL ES, and `examples/programs/gb/emu.oms` (the Game Boy emulator) starts on a phone and shows its game library; playing games on a phone is still being tested. Only arm64 has been tried, on a single device. Details: [syntax guide, section 2](docs/guide/OMOGISCRIPT_SYNTAX_GUIDE.md).

**Linux (experimental) and macOS.** The engine builds on x86_64 Linux with LLVM 23 ([build steps](docs/guide/BUILD_LINUX.md)) and console programs and file reading work. Much of the standard library is still Windows-only (threads, networking, audio and more), so larger programs such as the emulator do not build there yet. macOS has not been verified. See [Known issues](#known-issues).

## Quick tour

Run, watch, and build:

```
os file.oms                      # run (JIT)
os file.oms --watch              # restart on change; use for servers
os file.oms --make -o out.exe    # native build (-O 0..3)
os file.oms --target linux --make -o out
```

Use a C library by importing its header:

```
extern "lib.h", "lib.dll" { }
```

Use a package, or publish your own:

```
os pkg init app
os i github:alice/json
```

```
module Json = import "json";
```

## Documentation

All guides live in [`docs/`](docs/).

| If you want to... | Read |
|---|---|
| Learn the language (also written for AI assistants) | [`OMOGISCRIPT_SYNTAX_GUIDE.md`](docs/guide/OMOGISCRIPT_SYNTAX_GUIDE.md) |
| Use or publish packages | [`PACKAGES.md`](docs/guide/PACKAGES.md) |
| Draw, build GUIs or terminal UIs | [`OMOGISCRIPT_UI_CANVAS_GUIDE.md`](docs/guide/OMOGISCRIPT_UI_CANVAS_GUIDE.md) |
| Use interfaces and `can as` | [`OMOGISCRIPT_INTERFACES_AND_CAN_AS_GUIDE.md`](docs/guide/OMOGISCRIPT_INTERFACES_AND_CAN_AS_GUIDE.md) |
| Build the engine from source | [`buildinstructions.md`](docs/compiler/buildinstructions.md) |
| See known bugs and limits | [`OMOGISCRIPT_BUGS_AND_LIMITATIONS.md`](docs/OMOGISCRIPT_BUGS_AND_LIMITATIONS.md) |
| See what is left to fix | [`OMOGISCRIPT_GAPS_AND_FIXES.md`](docs/internal/OMOGISCRIPT_GAPS_AND_FIXES.md) |
| See what changed | [`CHANGELOG.md`](CHANGELOG.md) |

Looking up the standard library: you don't need to memorise it. Ask the engine:

```
os --doc-show standard/1/Console.oms
os --doc-search standard/1/std.oms <name>
```

### Using an AI assistant

The syntax guide is written so an AI can follow it. Give your assistant `OMOGISCRIPT_SYNTAX_GUIDE.md` and tell it to write complete, runnable `.oms` files. It should ask you for `--doc-show` output instead of guessing a module's API.

## Editor support

A VS Code extension provides a language server, formatter and debugger (hover, completion, go to definition, rename, outline). See section 17 of the syntax guide for installation.

## Examples

Runnable examples are in [`examples/`](examples/), including a Game Boy core and a benchmark suite (`benchmarks/`).

## Known issues

Honest list, so nothing surprises you:

- **`safe` blocks are partial.** Only some static checks exist. Do not treat `safe` code as memory-safe. There are no runtime bounds, null or overflow checks; `--safety-check` is a compile-time lint that finds some of these mistakes.
- **`try`/`catch` is experimental.**
- **Narrowing warns but wraps:** out-of-range literals and implicit narrowing produce a warning and still wrap (they are errors inside `safe`, at the sites it covers).
- **`.value` on an empty `T?` returns 0 silently.**
- **Text templates:** a backtick template used inline lives in one of 8 rotating 512-byte buffers, so it can be cut off or overwritten; print it at once or store it with `let`. A stored one is never freed.
- **Ownership gaps:** copying a struct that holds a `List` shares the list (double free), overwriting an owning field leaks the old value, and `List<T>` does not destroy or deep-copy its elements.
- **Not built yet:** traits, interface inheritance and generics, smart pointer library types, untyped lambda parameters.
- **Packages:** no solver across packages, no registry beyond GitHub tags, `devDependencies` are read but not resolved.
- **Platforms:** JIT needs host OS = target OS. Windows is the main platform. Android (arm64, one phone) and Linux (x86_64) are experimental and cover only part of the standard library; macOS support has not been verified.

Full lists: `OMOGISCRIPT_BUGS_AND_LIMITATIONS.md`, `OMOGISCRIPT_GAPS_AND_FIXES.md` and section 16 of the syntax guide.

## Performance

The benchmark suite is in [`benchmarks/`](benchmarks/) (fib, sieve, nbody, spectral, fannkuch, trees). `benchmarks/run_bench.ps1` runs OmogiScript (JIT and AOT) against a C reference built with gcc or clang at `-O3 -march=native`, and against whichever of Python, JavaScript, Go, Rust, C# and Java are installed.

Results depend on the machine, OS and compiler versions, so no figures are quoted here. Run it on yours. Any published figure will list its setup next to it.

## Contributing

Bug reports and suggestions are welcome: [open an issue](https://github.com/omogiscript/omogiscript/issues/new/choose) (there are templates for bugs, feedback and suggestions). When reporting a compiler bug, please include a minimal repro, the exact command you ran, and the full engine output.

## License

OmogiScript is released under MIT-0 (MIT No Attribution): you may use, modify, copy and redistribute it, with attribution appreciated but not required. See [`LICENSE`](LICENSE).

The repository and its releases also bundle or link third-party components that keep their own licenses. They are listed in [`THIRD_PARTY.md`](THIRD_PARTY.md).