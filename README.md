<p align="center">
  <img src="editors/vscode/icons/omogiscript-logo-animated-loop.svg" alt="OmogiScript logo" width="160">
</p>

# OmogiScript

**OmogiScript is a systems language that runs like a script.** A web browser, a web server, an operating system, game console emulators and a circuit simulator are all written in it.

One language and one toolchain, from a script to bare metal.

![A web browser written in OmogiScript rendering godotengine.org, with its inspector open](docs/media/browser.png)

![cerqts, a circuit simulator written in OmogiScript, running a game console CPU](docs/media/cerqts.png)

<!-- GIF: a console level running in cerqts, zooming into its CPU chip -> docs/media/console.gif -->
<!-- GIF: the emulator suite on an Android phone -> docs/media/android.gif -->

## Built with OmogiScript

OmogiScript is proven by what is written in it.

| Project | What it is | Where |
|---|---|---|
| **Web browser** | Own HTML parser, CSS engine, network loader and JavaScript engine, drawn through the standard UI library. Renders real pages such as the godotengine.org homepage. | `examples/graphics/osbrowser/` |
| **Operating system** | A UEFI OS with a window manager and apps (terminal, text editor, file explorer, system monitor, settings, about). Boots in QEMU. | `examples/systems/mini_os/` |
| **omsgrep** | A grep clone. Ships next to the engine on Windows and is used to search the standard library and source. | `examples/programs/omsgrep/` |
| **Web server and site** | A pharmacy stock and sales site with user roles, served by the standard `HttpServer` module and stored in SQLite. | `examples/programs/pharmacy/` |
| **Emulators** | Game Boy, Game Boy Color, Game Boy Advance, PS1 and N64 cores behind one front end. The whole suite runs on Android. | `examples/programs/gb/` |
| **[cerqts](https://github.com/omogiscript/cerqts)** | A circuit simulator for building your own Arduinos, CPUs and computers: draw a circuit, write a sketch and run both together. Includes an ATmega328P (AVR) core, analog parts, logic parts, a sketch editor and serial monitor, and chips you design yourself that nest at any depth. Also runs on Android. Examples include an 8-bit computer built from logic parts and a small game console. | separate repository |
| **[textkit-oms](https://github.com/omogiscript/textkit-oms)** | Text editing for OmogiScript apps: a drop-in editor widget plus headless `Editor`, `Doc`, `Term` and `Highlighter` pieces. Installed as a package (`oms pkg add textkit_oms github:omogiscript/textkit-oms`); used by cerqts and omscode. | separate repository |
| **[omscode](https://github.com/omogiscript/omscode)** | A code editor built on textkit-oms: custom title bar, selection, clipboard, undo/redo, find and a built-in terminal. | separate repository |
| **[yaphe-engine](https://github.com/omogiscript/yaphe-engine)** | A 2D and 3D rigid-body physics engine with wheels, differential-drive robots and distance sensors. Built first for cerqts. v0.0.1 draft, used by cerqts. | separate repository |

## Try it

```
module Console = import "standard/1/Console.oms";

function main() => int {
    Console.println("Hello, OmogiScript");
    return 0;
}
```

```
oms hello.oms
```

## Install

**One command** installs the newest build, nightlies included.

Linux x86_64:

```bash
curl -fsSL https://raw.githubusercontent.com/omogiscript/omogiscript/main/tools/installer/install.sh | sh
```

Windows x64 (PowerShell):

```powershell
irm https://raw.githubusercontent.com/omogiscript/omogiscript/main/tools/installer/install.ps1 | iex
```

To install by hand instead, follow the steps below.

**Prebuilt (Windows x64 and Linux x86_64).** Download from [Releases](https://github.com/omogiscript/omogiscript/releases). Builds marked "Pre-release" are nightlies. Under "Assets", pick `omogiscript-<tag>-linux-x86_64.tar.gz` or `omogiscript-<tag>-windows-x64.zip`, plus `SHA256SUMS.txt`.

### Linux

Tested on Ubuntu 24.04. The binaries need glibc 2.38 or newer, so Ubuntu 22.04 and Debian 12 are too old. Other distributions are untested and need the equivalent packages.

1. Install the libraries. Console programs run without the graphics ones (GLFW, shaderc and so on).

```bash
sudo apt-get update
sudo apt-get install -y curl libcurl4t64 libxml2 libglfw3 libgl1 libvulkan1 libshaderc1 libwebp7
sudo apt-get install -y gcc g++    # for --make
```

2. Download, verify and extract. Replace the tag with the release you want.

```bash
TAG=nightly-2026-12-26-cae37fe
URL=https://github.com/omogiscript/omogiscript/releases/download/$TAG
curl -LO $URL/omogiscript-$TAG-linux-x86_64.tar.gz
curl -LO $URL/SHA256SUMS.txt
sha256sum -c --ignore-missing SHA256SUMS.txt
tar -xzf omogiscript-$TAG-linux-x86_64.tar.gz
cd omogiscript-$TAG-linux-x86_64
```

3. Add the folder to your PATH and check it works (bash; for zsh use `~/.zshrc`).

```bash
echo "export PATH=\"$PWD:\$PATH\"" >> ~/.bashrc
source ~/.bashrc
oms --version
```

If `--make` finds no compiler, builds that include automatic linker setup offer to install one, or you can run `oms --setup linux`.

### Windows

1. Download the `.zip` and `SHA256SUMS.txt`, and compare the hash shown by `Get-FileHash <zip file>` with the one listed.
2. Extract the zip and open PowerShell in the folder that contains `oms.exe`.
3. Add it to your PATH, then open a new terminal and run `oms --version`.

```powershell
$user = [Environment]::GetEnvironmentVariable("Path", "User")
[Environment]::SetEnvironmentVariable("Path", "$user;$PWD", "User")
```

Native builds (`--make`) also need a C toolchain.

**Windows installer.** You can build one with `tools/installer/build-installer.ps1` (needs Inno Setup 6). Its "Add OmogiScript to PATH" option sets up PATH for you.

To build the engine from source instead, follow [`docs/compiler/buildinstructions.md`](docs/compiler/buildinstructions.md). LLVM is not in the repository (`dependencies/llvm` is git-ignored), so you have to supply it. The engine is built as `oms.exe`. Add that folder to your PATH.

Check it works with `oms --version`.

**Android (arm64).** `oms --target android --run file.oms` builds a debug APK, installs it with adb and starts it; `oms --setup android` finds or installs the SDK and NDK pieces. The standard library has Android overlays for windows, input, threads, files, audio and OpenGL ES. 

Working on Android: the whole emulator suite, touch, rotation, the on-screen keyboard, storage, audio, threads, and 2D and 3D graphics. So far only arm64 on a single device has been tried.

 Details: [syntax guide, section 2](docs/guide/OMOGISCRIPT_SYNTAX_GUIDE.md).

**Linux and macOS.** The engine builds on x86_64 Linux with LLVM 23 ([build steps](docs/guide/BUILD_LINUX.md)). The browser, emulators and other programs built so far run on Linux. Not every standard library module is necessarily covered. macOS and iOS are untested.

## Updating

Release builds tell you when a newer version is out.

```
oms update                     # install the latest on your channel
oms update --check             # only look
oms update --channel stable    # switch to official releases
oms update --channel nightly   # switch to nightly builds
oms uninstall                  # remove OmogiScript, keeping your own files
oms uninstall --purge          # and the build cache
```

Stable is the recommended channel once an official release is out. Nightly has the newest changes, and the standard library may break between builds.

Set `OMS_NO_UPDATE_CHECK=1` to turn off the update notice. Builds you compile yourself do not check for updates.

## Quick tour

```
oms file.oms                      # run (JIT)
oms file.oms --watch              # restart on change; use for servers
oms --make -o out.exe file.oms    # native build (-O 0..3)
oms --target linux --make -o out file.oms
oms --target uefi --make file.oms                    # build a UEFI app (see below)
```

**UEFI apps** need `lld-link`, LLVM's linker for PE binaries, even on Linux. Add `--run` to boot the app in QEMU, which also needs UEFI firmware and a display. On Ubuntu 24.04:

```bash
sudo apt-get install -y lld qemu-system-x86 ovmf
oms --target uefi --make --entry efi_main --run examples/systems/serial_hello.oms
```

With `--run`, leave out `-o`, or point it inside an `EFI/BOOT/` folder. If `lld-link` is not on your PATH, pass `--toolchain <folder containing lld-link>`.

Use a C library by importing its header:

```
extern "lib.h", "lib.dll" { }
```

Use a package, or publish your own:

```
oms pkg init app
oms i github:alice/json
```

```
module Json = import "json";
```

## Why OmogiScript

- **Script-like:** `oms file.oms` runs through the JIT. No build system needed. `--watch` restarts on change.
- **Native:** `oms --make -o out.exe file.oms` builds ahead of time through LLVM (`-O 0..3`). Targets: windows, linux, macos, android, ios, wasm, uefi.
- **C and C++ interop:** import a header and call the library directly, including templates and overloaded functions. No binding code to write. (C++ exceptions and non-trivial classes are untested.)
- **App UIs with CSS:** the standard UI library has its own CSS subset engine with flexbox, a limited grid and `@media` queries that re-apply on resize.
- **Android from one command:** builds a signed APK, installs it and launches it. The emulator suite and the cerqts circuit simulator run on Android.
- **Bare metal:** freestanding UEFI apps, inline `asm`, `interrupt`/`naked` functions, `packed`, `align`, `volatile`.
- **Packages:** push, install and update libraries, with GitHub tags as the registry. In real use: cerqts builds on yaphe-engine and textkit-oms, and omscode on textkit-oms.
- **One language for everything:** tools, tests, build steps and helper scripts are plain `.oms` files. No Python, PowerShell or Makefile layer.

## Learn it once, add what you need

A new kind of project should not mean starting over with a new language. The syntax and the `oms` command stay the same, and you learn the part your project needs.

| You want to... | Start with |
|---|---|
| Write a quick script | `oms file.oms`, `Console`, `fs` |
| Build a web server | `HttpServer`, `Json`, `--watch` |
| Make a GUI or game | `Ui`, `Canvas` |
| Ship a native program | `--make`, `defer`, `arena` |
| Go to bare metal | `--target uefi`, `asm`, `volatile` |

Each area still has its own concepts to learn, and platform support varies (see [Known issues](#known-issues)). One language does not mean one giant program: you can write small tools that each do one job, like `omsgrep`.

The syntax is close to C++ and JavaScript, with C-like semantics: explicit types, pointers, manual memory with `defer`, `arena` and destructors, plus classes, interfaces, closures, generics, ranges and `match`.

## Why not the language you already use?

If it already does the job well, keep using it. Established languages have bigger ecosystems, more documentation and more help available. Use Rust if you need compile-time memory safety, and Zig if you want a more widely used low-level language.

OmogiScript is for work that spans several jobs: scripts, native programs, UIs, servers and bare metal. It lets you keep one syntax and toolchain across those. You control memory yourself, with help from `defer`, destructors, arenas and smart pointers (`Unique`, `Shared` and `Weak`). The ecosystem is still young, so expect rough edges.

## Performance

**Fast:** in a December 2026 run of 14 benchmarks (i7-1165G7, Windows, best of 3), geomean slowdown versus C was 1.28x (AOT) and 1.26x (JIT), level with Rust (1.28x) and ahead of Go (1.44x), Java and .NET (1.61x) and Node (2.59x) on the same suite. Setup and caveats are in the [benchmarks](benchmarks/) and the syntax guide.

The benchmark suite is in [`benchmarks/`](benchmarks/): 14 benchmarks (fib, sieve, nbody, spectral, fannkuch, trees, mandelbrot, matmul, collatz, sort, hash, queens, editdist, crc32) in one OmogiScript program, `bench.oms`, taking the benchmark and size as arguments. Every run checks its own answer and prints PASS, FAIL or N/A. `benchmarks/run_bench.ps1` runs OmogiScript (JIT and AOT) against a C reference built with gcc or clang at `-O3 -march=native`, and against whichever of Python, JavaScript, Go, Rust, C# and Java are installed; each language's output must match C.

Results depend on the machine, OS and compiler versions. A December 2026 run (i7-1165G7, Windows) is quoted above and tabulated in [`benchmarks/BENCHMARKS.md`](benchmarks/BENCHMARKS.md); run the suite on your own machine to compare. OmogiScript is slower than C on call-heavy recursion (`fib`, about 3.3x AOT), allocation-heavy `trees` (about 3.2x) and `collatz` (about 2.2x), and faster than C on some benchmarks such as `matmul` and `fannkuch`.

## Editor support

A VS Code extension provides a language server, formatter and debugger (hover, completion, go to definition, rename, outline). Install [OmogiScript Language Server](https://marketplace.visualstudio.com/items?itemName=omogiscript.omogiscript-langserver) from the Visual Studio Marketplace, search for "OmogiScript" in the Extensions view, or run `code --install-extension omogiscript.omogiscript-langserver`. The engine is a separate download (see [Install](#install)).

Safety help is there when you want it: the extension shows safety hints by default (you can turn them off) and has a safety check action that runs `--safety-check`, and `safe` regions add stricter compile-time checks to the code you choose. These checks are partial, there are no runtime checks yet, and none of it guarantees memory safety.

## Documentation

New here? Try [Your first 30 minutes](docs/guide/TUTORIAL.md).

**For details, use the [syntax guide](docs/guide/OMOGISCRIPT_SYNTAX_GUIDE.md).** It is the complete reference for the language, the toolchain, FFI, bare metal, packages and editor tooling, and it is written so an AI assistant can follow it too.

| If you want to... | Read |
|---|---|
| Learn and look up the language | [`OMOGISCRIPT_SYNTAX_GUIDE.md`](docs/guide/OMOGISCRIPT_SYNTAX_GUIDE.md) |
| Use or publish packages | [`PACKAGES.md`](docs/guide/PACKAGES.md) |
| Draw, build GUIs or terminal UIs | [`OMOGISCRIPT_UI_CANVAS_GUIDE.md`](docs/guide/OMOGISCRIPT_UI_CANVAS_GUIDE.md) |
| Use interfaces and `can as` | [`OMOGISCRIPT_INTERFACES_AND_CAN_AS_GUIDE.md`](docs/guide/OMOGISCRIPT_INTERFACES_AND_CAN_AS_GUIDE.md) |
| Build the engine from source | [`buildinstructions.md`](docs/compiler/buildinstructions.md) |
| See what is left to fix | [`KNOWN_ISSUES.md`](docs/KNOWN_ISSUES.md) |
| See what changed | [`CHANGELOG.md`](CHANGELOG.md) |

You do not need to memorise the standard library. Ask the engine, or search it with `grep` (Linux) or the bundled `omsgrep` (Windows):

```
oms --doc-show standard/1/Console.oms
oms --doc-search standard/1/std.oms <name>
grep -rn "Vec2" standard/1       # Linux
omsgrep -rn "Vec2" standard/1    # Windows
```

### Using an AI assistant

Give your assistant `OMOGISCRIPT_SYNTAX_GUIDE.md` and tell it to write complete, runnable `.oms` files. It should ask you for `--doc-show` output instead of guessing a module's API. To give it the full picture, also point it at this README (for the project list and what is native versus OmogiScript) and at the `src/mod.oms` of any package you use.

For any screen, also give it the [UI guide](docs/guide/OmogiScript%20UI%20guide.md) and tell it to start from [`examples/programs/ui_app/app.oms`](examples/programs/ui_app/app.oms).

## Examples

Runnable examples are in [`examples/`](examples/): programs (browser, omsgrep, emulators), systems (the UEFI OS), and a 14-benchmark suite in `benchmarks/`.

## What is written in OmogiScript, and what is not

- **The compiler and engine** (`oms`, command `oms`) are C++ on LLVM.
- **The standard library is OmogiScript.** Modules such as `Console`, `String`, `List`, `Map`, `Json`, `Http`, `HttpServer`, `Thread`, `Canvas`, `Ui`, `Gui` and `Fs` are `.oms` source files under `standard/1/`.
- **Native libraries are used, not rewritten.** Where the library needs sqlite, libcurl, Vulkan, OpenGL, GLFW, OpenAL, OpenSSL, ffmpeg or similar, the wrapper is a header import (`extern "lib.h", "lib.dll" { }`) in a small `.oms` file under `standard/1/c/`. There are no hand-written C binding layers.
- **The only C shims** are a few native helpers built per target (stb, miniaudio, glfw), listed in `deps.json`.
- **Packages are plain OmogiScript source** fetched from GitHub tags. cerqts, textkit-oms, omscode and yaphe-engine contain no `extern` declarations at all: they are pure `.oms`, built on the standard library. (A package may bundle native headers and binaries under `native/`; none of these do.)
- **Platform overlays:** per-platform files in `standard/1/platform/<name>/` replace the shared ones at build time (for example the Android window, input, audio and file code), all in OmogiScript.

## Status and known issues

> **Status: 0.0.1 preview.** The syntax is frozen and the compiler is in beta. Runs on Windows, Linux and Android; macOS and iOS are untested. Memory is managed manually and safety checks are partial. See [Status and known issues](#status-and-known-issues).

Honest list, so nothing surprises you:

- **`safe` blocks are partial.** Only some static checks exist. Do not treat `safe` code as memory-safe. Inside `safe` there are runtime checks for divide by zero, fixed array bounds, shift counts, null pointers and signed integer overflow (`--checks=all` applies them everywhere), but no narrowing or raw-pointer bounds checks; `--safety-check` is a compile-time lint that finds some of these mistakes.
- **`try`/`catch` limits:** a thrown value must fit in 256 bytes, a caught derived class is sliced to the base type, and under the JIT, UEFI and wasm it is not thread-safe.
- **Narrowing warns but wraps:** out-of-range literals and implicit narrowing produce a warning and still wrap (they are errors inside `safe`, at the sites it covers).
- **`.value` on an empty `T?` stops the program** with an error; check `!= null` or use `valueOr`.
- **Text templates:** a template used inline uses 64 rotating 512-byte buffers, so print it at once or store it with `let`; a text of 512 bytes or more gets its own heap block and is not cut off (never freed). A stored one is never freed either.
- **Ownership gaps:** `List<T>` destroys its elements on `free()`, `clear()`, `set()`, `pop()`, `removeAt()` and at scope exit. Overwriting a struct that owns a `List` frees the old buffer (100000 overwrites of a 4 KB list stayed at about 5 MB). Copying a list, or a struct that holds one, gives an independent buffer, and copying a struct with a destructor is a compile error unless it has a copy constructor. `Unique`, `Shared` and `Weak` are in `standard/1/Memory.oms`; `Shared` is not thread-safe and using a value after `take()` is not checked.
- **Not built yet:** generics, overloads, classes and interfaces (with inheritance) all work. What is missing is narrower: generic interfaces and statics, converting a child interface pointer to its parent, and untyped lambda parameters.
- **Packages:** no solver across packages, no registry beyond GitHub tags, `devDependencies` are read but not resolved.
- **Platforms:** JIT needs host OS = target OS. Programs built so far run on Windows, Linux (x86_64) and Android (arm64, one phone). Standard library modules those programs do not use may still be missing on Linux or Android. macOS and iOS are untested.

Full lists: `docs/KNOWN_ISSUES.md` and section 16 of the syntax guide.

## Contributing

Bug reports and suggestions are welcome: [open an issue](https://github.com/omogiscript/omogiscript/issues/new/choose) (there are templates for bugs, feedback and suggestions). When reporting a compiler bug, please include a minimal repro, the exact command you ran, and the full engine output.

## License

OmogiScript is released under MIT-0 (MIT No Attribution): you may use, modify, copy and redistribute it, with attribution appreciated but not required. See [`LICENSE`](LICENSE).

The repository and its releases also bundle or link third-party components that keep their own licenses. They are listed in [`THIRD_PARTY.md`](THIRD_PARTY.md).