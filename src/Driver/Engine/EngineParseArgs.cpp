#include "omogiscript/Driver/BoardLayout.h"
#include <fstream>
#include <iterator>
#include <stdexcept>
#include "EngineInternal.h"

namespace Omogiscript {

std::expected<Config, std::string> 
Engine::parseArguments(int argc, char* argv[]) noexcept {
    OMOGISCRIPT_PROFILE_FUNCTION();
    if (argc > MAX_ARGS) OMOGISCRIPT_UNLIKELY {
        return std::unexpected("Too many arguments (" + std::to_string(argc - 1) + " given, the limit is " + std::to_string(MAX_ARGS) + ").");
    }

    // `oms pkg <command>` (alias `pckg`) and the shortcuts `oms install` / `oms i`: package manager. Only as the
    // FIRST argument, so `oms main.oms pkg` still passes `pkg` to the script.
    if (argc > 1) {
        const std::string_view first = argv[1];
        if (first == "pkg" || first == "pckg" || first == "install" || first == "i") {
            std::exit(runPkgCli(argc, argv));
        }
        if (first == "lib") std::exit(runLibCli(argc, argv));
    }

    if (hasFlag(argc, argv, "--format") || hasFlag(argc, argv, "--format-all")) {
        std::exit(runFormatCli(argc, argv, {toolchainRoot().string()}));
    }

    Config config;
    config.rawArgs.assign(argv, argv + argc);
    bool fileSpecified = false;
    bool clearCache = false;
    g_noCache = false;
    config.targetArch = TargetArch::Auto;
    config.targetOS = TargetOS::Auto;
    perf::ScopedTimer parseTimer(currentStats_.parseTime);

    for (int i = 1; i < argc; ++i) {
        std::string_view arg(argv[i]);

        // Once a source file is given, every remaining token belongs to the script, including a "--"
        // (`oms main.oms -- -n file` must hand "--" to the script so it can end its own options).
        if (fileSpecified) {
            for (int j = i; j < argc; ++j)
                config.scriptArgs.emplace_back(argv[j]);
            break;
        }
        // Before any source file, "--" ends the engine's own options: what follows is the script's.
        if (arg == "--") {
            for (int j = i + 1; j < argc; ++j)
                config.scriptArgs.emplace_back(argv[j]);
            break;
        }

        auto handlerIt = ArgumentParser::argHandlers.find(arg);
        if (handlerIt != ArgumentParser::argHandlers.end()) {
            std::span<char*> args(argv + i + 1, argc - i - 1);
            auto result = handlerIt->second(config, args);
            if (result != ParseResult::Success) {
                currentStats_.result = result;
                const bool hasValue = i + 1 < argc;
                return std::unexpected(describeOptionError(std::string(arg), hasValue ? argv[i + 1] : "", hasValue,
                                                           result == ParseResult::MissingValue));
            }
            // The handler shrinks `args` by the tokens it consumed: skip exactly that many.
            // (Computed in int: the old size_t expression came out as -consumed, which moved `i` BACK,
            //  so `--target linux` re-parsed itself forever.)
            i += (argc - i - 1) - static_cast<int>(args.size());
        } else if (arg == "--verbose") {
            config.diagnostics.verbose = true;
        } else if (arg == "--diag-json") {
            console.setDiagJson(true);   // one JSON object per diagnostic on stdout; logs go to stderr
        } else if (arg == "--execute") {
            config.mode = CompileMode::JIT;
        } else if (arg == "--make") {
            config.mode = CompileMode::AOT;
        } else if (arg == "--dry") {
            config.mode = CompileMode::DryCompile;
        } else if (arg == "--safety-check" || arg == "--safety-warnings") {
            SafeRegions::checkEverything() = true;
        } else if (arg == "--checks=all") {
            SafeRegions::checkAllAtRuntime() = true;
            g_noCache = true;   // the cache is not keyed on this flag
        } else if (arg == "--no-bounds-warnings") {
            SafeRegions::boundsGuesses() = false;
        } else if (arg == "--fix") {
            FixSuggestions::enabled() = true;
        } else if (arg == "--no-cache") {
            g_noCache = true;
        } else if (arg == "--clear-cache") {
            clearCache = true;
        } else if (arg == "--native") {
            config.cpuFeatures = "native";
        } else if (arg == "--version") {
            printVersion();
            std::exit(0);
        } else if (arg == "--help") {
            printUsage();
            std::exit(0);
        } else if (arg == "--list-targets") {
            listTargets();
            std::exit(0);
        } else if (arg == "--setup") {
            std::string setupError;
            const int code = runSetupCommand(argc, argv, i, config, setupError);
            if (code < 0) return std::unexpected(setupError);
            std::cout.flush();
            std::exit(code);
        } else if (arg == "--show-host-info") {
            // Assuming TargetInfo::printHostInfo exists
            std::exit(0);
        } else if (arg == "--all" || arg == "--html" || arg == "--split") {
            // flags read by the --doc* options (they scan the whole command line); ignored otherwise
        } else if (arg == "--kind" || arg == "--limit") {
            ++i;   // value is read by the --doc* options
        } else if (arg == "--doc") {
            // --doc <module or file> [-o <file.md>]: print the file's /// docs as Markdown, then exit.
            // <module> may be written like an import: "std/Console" -> standard/1/Console.oms
            if (i + 1 >= argc) return std::unexpected("--doc needs a module or file, e.g. --doc std/Console or --doc ./standard/1/Console.oms");
            const std::string target = argv[++i];
            if (const auto problem = pathProblem("--doc", target, resolveDocTarget(target)); !problem.empty()) {
                return std::unexpected(problem);
            }
            std::string docOut;
            for (int j = 1; j + 1 < argc; ++j) {
                const std::string_view a(argv[j]);
                if (a == "-o" || a == "--output") docOut = argv[j + 1];
            }
            bool html = false;
            for (int j = 1; j < argc; ++j) {
                if (std::string_view(argv[j]) == "--html") html = true;
            }
            std::string markdown, docError;
            const bool docOk = html ? generateDocsHtml(resolveDocTarget(target), markdown, docError)
                                    : generateDocsMarkdown(resolveDocTarget(target), markdown, docError);
            if (!docOk) {
                return std::unexpected("--doc: " + docError);
            }
            if (docOut.empty()) {
                std::cout << markdown;
            } else {
                std::ofstream out(docOut, std::ios::binary);   // UTF-8, no BOM
                if (!out) return std::unexpected("Cannot write '" + docOut + "'");
                out << markdown;
            }
            std::exit(0);
        } else if (arg == "--doc-all") {
            // --doc-all <root file> [--split] [--html] [-o <file | dir>]: document a whole library, then exit.
            // Every file the root imports/includes is documented once, sorted alphabetically.
            //   --doc-all standard/1/std.oms                 -> docs/std.md
            //   --doc-all standard/1/std.oms --split         -> docs/std/index.md + one .md per module
            //   --doc-all standard/1/std.oms --split -o out  -> out/index.md + ...
            //   add --html for web pages with a sidebar and search (docs/std.html, or docs/std/index.html with --split)
            if (i + 1 >= argc) return std::unexpected("--doc-all needs a root file, e.g. --doc-all ./standard/1/std.oms");
            const std::string rootArg = argv[++i];
            const std::string rootFile = resolveDocTarget(rootArg);
            if (const auto problem = pathProblem("--doc-all", rootArg, rootFile); !problem.empty()) {
                return std::unexpected(problem);
            }
            bool split = false;
            bool html = false;
            std::string docOut;
            for (int j = 1; j < argc; ++j) {
                const std::string_view a(argv[j]);
                if (a == "--split") split = true;
                else if (a == "--html") html = true;
                else if ((a == "-o" || a == "--output") && j + 1 < argc) docOut = argv[j + 1];
            }
            if (docOut.empty()) {
                const std::string stem = std::filesystem::path(rootFile).stem().string();
                docOut = split ? "docs/" + stem : "docs/" + stem + (html ? ".html" : ".md");
            }
            std::string docError;
            if (!generateLibraryDocs(rootFile, docOut, split, html, docError)) {
                return std::unexpected("--doc-all: " + docError);
            }
            std::cout << "Wrote " << docOut << "\n";
            std::exit(0);
        } else if (arg == "--doc-search") {
            // --doc-search <root file> <query> [--kind <kind>] [--limit <n>]: find documented items, then exit.
            //   --doc-search standard/1/std.oms "read file"
            //   --doc-search standard/1/std.oms String.trim --kind method --limit 5
            // <kind>: module, function, method, struct, class, enum, field, constant, variable,
            //         type (struct/class/enum), member (method/field)
            if (i + 2 >= argc) return std::unexpected("--doc-search needs a root file and a query, e.g. --doc-search ./standard/1/std.oms trim  (optional: --kind <kind> --limit <n>)");
            const std::string rootArg = argv[++i];
            const std::string rootFile = resolveDocTarget(rootArg);
            if (const auto problem = pathProblem("--doc-search", rootArg, rootFile); !problem.empty()) {
                return std::unexpected(problem);
            }
            const std::string query = argv[++i];
            std::string kind;
            size_t limit = 0;
            for (int j = 1; j + 1 < argc; ++j) {
                const std::string_view a(argv[j]);
                if (a == "--kind") kind = argv[j + 1];
                else if (a == "--limit") {
                    try { limit = std::stoul(argv[j + 1]); }
                    catch (...) { return std::unexpected("Invalid value for argument: --limit"); }
                }
            }
            std::string result, docError;
            if (!searchLibraryDocs(rootFile, query, kind, limit, result, docError, console.isColorEnabled(), hasFlag(argc, argv, "--all"))) {
                return std::unexpected("--doc-search: " + docError);
            }
            std::cout << result;
            std::exit(0);
        } else if (arg == "--doc-list") {
            // --doc-list <root file> [--kind <kind>] [-o <file.md>]: one Markdown file listing everything
            // that is documented (module by module, one line per item), then exit. Good for showing
            // people what a library offers.
            //   --doc-list standard/1/std.oms                      -> docs/std-index.md
            //   --doc-list standard/1/std.oms --kind function    -> only functions
            //   --doc-list standard/1/std.oms -o -                 -> print to the console instead
            if (i + 1 >= argc) return std::unexpected("--doc-list needs a root file, e.g. --doc-list ./standard/1/std.oms");
            const std::string rootArg = argv[++i];
            const std::string rootFile = resolveDocTarget(rootArg);
            if (const auto problem = pathProblem("--doc-list", rootArg, rootFile); !problem.empty()) {
                return std::unexpected(problem);
            }
            std::string kind, docOut;
            for (int j = 1; j + 1 < argc; ++j) {
                const std::string_view a(argv[j]);
                if (a == "--kind") kind = argv[j + 1];
                else if (a == "-o" || a == "--output") docOut = argv[j + 1];
            }
            if (docOut.empty()) {
                docOut = "docs/" + std::filesystem::path(rootFile).stem().string() + "-index.md";
            }
            std::string result, docError;
            if (!listLibraryDocs(rootFile, kind, result, docError, hasFlag(argc, argv, "--all"))) {
                return std::unexpected("--doc-list: " + docError);
            }
            if (docOut == "-") {
                std::cout << result;
            } else {
                const std::filesystem::path outFile(docOut);
                std::error_code ec;
                if (outFile.has_parent_path()) std::filesystem::create_directories(outFile.parent_path(), ec);
                std::ofstream out(outFile, std::ios::binary);   // UTF-8, no BOM
                if (!out) return std::unexpected("Cannot write '" + docOut + "'");
                out << result;
                std::cout << "Wrote " << docOut << "\n";
            }
            std::exit(0);
        } else if (arg == "--doc-show") {
            // --doc-show <module or file> [--kind <kind>]: list everything documented in ONE file on the
            // console (kind, signature, summary, line), then exit. <module> may be written like an import.
            //   --doc-show std/Console
            //   --doc-show ./standard/1/String.oms --kind method
            if (i + 1 >= argc) return std::unexpected("--doc-show needs a module or file, e.g. --doc-show std/Console or --doc-show ./standard/1/Console.oms");
            const std::string target = argv[++i];
            const std::string file = resolveDocTarget(target);
            if (const auto problem = pathProblem("--doc-show", target, file); !problem.empty()) {
                return std::unexpected(problem);
            }
            std::string kind;
            for (int j = 1; j + 1 < argc; ++j) {
                if (std::string_view(argv[j]) == "--kind") kind = argv[j + 1];
            }
            std::string result, docError;
            if (!showFileDocs(file, target, kind, hasFlag(argc, argv, "--all"), console.isColorEnabled(), result, docError)) {
                return std::unexpected("--doc-show: " + docError);
            }
            std::cout << result;
            std::exit(0);
        } else if (arg == "--entry") {
            if (i + 1 >= argc) return std::unexpected("--entry needs a function name, e.g. --entry main.");
            config.entry = argv[++i];
        } else if (arg == "--output" || arg == "-o") {
            if (i + 1 >= argc) return std::unexpected("--output needs a file path, e.g. -o out.exe.");
            config.outputPath = argv[++i];
            // "a.out" also means "no -o given", so keep a typed one distinct.
            if (config.outputPath == "a.out") config.outputPath = "./a.out";
        } else if (arg == "--run") {
            config.runAfterBuild = true;
        } else if (arg == "--package") {
            if (i + 1 >= argc) return std::unexpected("--package needs an application id, e.g. com.example.app.");
            config.androidPackage = argv[++i];
        } else if (arg == "--app-name") {
            if (i + 1 >= argc) return std::unexpected("--app-name needs the label to show under the app icon.");
            config.androidAppName = argv[++i];
        } else if (arg == "--qemu") {
            if (i + 1 >= argc) return std::unexpected("--qemu needs the path of qemu-system-x86_64.");
            config.qemuPath = argv[++i];
        } else if (arg == "--ovmf") {
            if (i + 1 >= argc) return std::unexpected("--ovmf needs the path of the OVMF/edk2 .fd firmware file.");
            config.ovmfPath = argv[++i];
        } else if (arg == "--keep-obj") {
            config.keepIntermediateFiles = true;
        } else if (arg == "--log-asm") {
            config.diagnostics.logAsm = true;
        } else if (arg == "--log-final-code") {
            config.diagnostics.logFinalCode = true;
        } else if (arg == "--show-metadata") {
            config.diagnostics.showMetadata = true;
        } else if (arg == "--enable-parallel-gc") {
            config.runtime.enableParallelGC = true;
        } else if (arg == "--enable-concurrent-gc") {
            config.runtime.enableConcurrentGC = true;
        } else if (arg == "-" || !arg.starts_with("-")) {
            config.filePath = std::string(arg);
            config.sourcePaths.push_back(std::string(arg));
            fileSpecified = true;
        } else {
            static const char* const otherOptions[] = {
                "--verbose", "--diag-json", "--execute", "--make", "--dry", "--safety-check", "--safety-warnings", "--no-bounds-warnings", "--checks=all", "--fix", "--native", "--version", "--help", "--list-targets", "--setup", "--show-host-info",
                "--doc", "--doc-all", "--doc-search", "--doc-list", "--doc-show", "--all", "--entry", "--output", "--keep-obj", "--log-asm",
                "--run", "--linker-script", "--board", "--qemu", "--ovmf", "--package", "--app-name",
                "--log-final-code", "--show-metadata", "--no-cache", "--clear-cache", "--enable-parallel-gc", "--enable-concurrent-gc"};
            std::vector<std::string> known;
            for (const auto& entry : ArgumentParser::argHandlers) known.emplace_back(entry.first);
            for (const char* o : otherOptions) known.emplace_back(o);
            std::string msg = "Unknown option '" + std::string(arg) + "'.";
            const std::string suggestion = closestOption(std::string(arg), known);
            if (!suggestion.empty()) msg += " Did you mean '" + suggestion + "'?";
            msg += " Run with --help to see all options.";
            return std::unexpected(msg);
        }
    }

    if (clearCache) {
        const std::string entryFile = config.sourcePaths.empty() ? std::string() : config.sourcePaths[0];
        const std::string dir = BuildCache::directoryFor(entryFile, customCacheDir(config));
        const size_t removed = BuildCache::clear(dir);
        console.log("Cleared " + std::to_string(removed) + " cache entries from " + dir);
        if (config.sourcePaths.empty()) std::exit(0);
    }

    if (!fileSpecified && config.sourcePaths.empty()) OMOGISCRIPT_UNLIKELY {
        return std::unexpected("No source file given. Usage: omogiscript [options] <file>  (use '-' to read from stdin, --help for all options).");
    }

    for (const auto& source : config.sourcePaths) {   // fail early, with a clear reason, if a source cannot be read
        if (source == "-") continue;
        if (const auto problem = pathProblem("Source file", source, source); !problem.empty()) {
            return std::unexpected(problem);
        }
    }

    if (config.mode == CompileMode::None) {
        config.mode = CompileMode::JIT;
    }

    if (config.mainSourceFile.empty() && !config.sourcePaths.empty()) {
        config.mainSourceFile = config.sourcePaths[0];
    }

    // Open the --debug log now, before the target/config detection below starts writing debug lines.
    startDebugLog(config.mainSourceFile.empty() ? config.filePath : config.mainSourceFile);

    // Android: one command builds the APK. An explicit shared-library request keeps the old behaviour.
    if (config.androidApk) {
        const std::string out = config.outputPath;
        const bool wantsLib = hasFlag(argc, argv, "--emit-sharedlib") || out.ends_with(".so");
        if (wantsLib) config.androidApk = false;
    }
    if (config.androidApk) {
        const std::string src = config.mainSourceFile.empty() ? config.filePath : config.mainSourceFile;
        const fs::path srcPath = (src.empty() || src == "-") ? fs::path("main.oms") : fs::path(src);
        const fs::path base = srcPath.parent_path();
        std::string stem = srcPath.stem().string();
        if (stem.empty()) stem = "app";
        if (config.androidAppName.empty()) config.androidAppName = stem;
        if (config.androidPackage.empty()) {
            std::string id;
            for (char c : stem) id += (std::isalnum(static_cast<unsigned char>(c)) ? static_cast<char>(std::tolower(static_cast<unsigned char>(c))) : '_');
            if (id.empty() || std::isdigit(static_cast<unsigned char>(id[0]))) id = "app" + id;
            config.androidPackage = "com.omogiscript." + id;
        }
        // In a project (omogi.json): bin/<Config>-android-arm64/<name>.apk, staging in bin-int/. Otherwise the old
        // <source folder>/build/android/ layout.
        fs::path stagingBase;
        const auto projectRoot = src.empty() || src == "-" ? std::nullopt : ProjectLayout::findProjectRoot(srcPath);
        if (projectRoot) {
            const std::string platform = ProjectLayout::platformDir(
                ProjectLayout::configName(config.debugInfo, config.optimization.level), "android", "arm64");
            stagingBase = ProjectLayout::objDir(*projectRoot, platform) / "staging";
            if (config.outputPath.empty() || config.outputPath == "a.out")
                config.outputPath = (ProjectLayout::binDir(*projectRoot, platform) / (stem + ".apk")).generic_string();
            ProjectLayout::ensureGitIgnore(*projectRoot);
        } else {
            if (config.outputPath.empty() || config.outputPath == "a.out")
                config.outputPath = (base / "build" / "android" / (stem + ".apk")).generic_string();
            stagingBase = fs::path(config.outputPath).parent_path() / "staging";
        }
        // The compiler writes the library here; packageAndroidApk() wraps it into the APK at outputPath.
        config.androidLib = (stagingBase / "lib" / "arm64-v8a" / "libmain.so").generic_string();
    }
    // A board block with `arch` chooses the target, so no flag is needed. --target still wins. Read here
    // because `target` blocks are resolved before the lexer reaches the board.
    bool targetFromCode = false;
    if (config.targetTriple.empty() && !config.uefi && !config.androidApk && !hasFlag(argc, argv, "--target")) {
        std::vector<std::string> sources(config.sourcePaths.begin(), config.sourcePaths.end());
        if (sources.empty()) sources.push_back(config.mainSourceFile.empty() ? config.filePath : config.mainSourceFile);
        for (const auto& path : sources) {
            if (path.empty() || path == "-") continue;
            std::ifstream in(path, std::ios::binary);
            const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
            if (text.find("arch") == std::string::npos) continue;
            try {
                const std::string triple = Boards::declaredTarget(text, config.aot.board, path).triple;
                if (triple.empty()) continue;
                config.targetTriple = triple;
                config.mode = CompileMode::AOT;
                targetFromCode = true;
                break;
            } catch (const std::runtime_error& error) {
                return std::unexpected(error.what());
            }
        }
    }
    // A board is a bare-metal RV32 one, so --board alone is enough.
    if (!config.aot.board.empty() && config.targetTriple.empty()) {
        config.targetTriple = "riscv32-unknown-none-elf";
        config.mode = CompileMode::AOT;
    }
    const bool rv32 = config.targetTriple.rfind("riscv32", 0) == 0;
    const bool cortexM = config.targetTriple.rfind("thumb", 0) == 0;
    const bool none = config.targetTriple.find("-none") != std::string::npos;
    const bool rv64 = none && config.targetTriple.rfind("riscv64", 0) == 0;
    const bool arm64 = none && config.targetTriple.rfind("aarch64", 0) == 0;
    const bool bareMetal = rv32 || cortexM || rv64 || arm64;
    // Every way of choosing these ends up as a triple, so arch and OS are set from it in one place.
    // Only bare metal exists for them, so they never inherit the host's OS.
    if (bareMetal) {
        config.targetArch = rv32 ? TargetArch::RISCV32 : rv64 ? TargetArch::RISCV64
                          : arm64 ? TargetArch::ARM64 : TargetArch::ARM32;
        config.targetOS = TargetOS::None;
        // The board's cpu and features are needed before the lexer reaches it, however the target was chosen.
        std::vector<std::string> sources(config.sourcePaths.begin(), config.sourcePaths.end());
        if (sources.empty()) sources.push_back(config.mainSourceFile.empty() ? config.filePath : config.mainSourceFile);
        for (const auto& path : sources) {
            if (path.empty() || path == "-") continue;
            std::ifstream in(path, std::ios::binary);
            const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
            try {
                const Boards::Declared board = Boards::declaredTarget(text, config.aot.board, path);
                if (!board.cpu.empty()) config.boardCpu = board.cpu;
                if (!board.features.empty()) config.boardFeatures = board.features;
            } catch (const std::runtime_error& error) {
                return std::unexpected(error.what());
            }
        }
    }
    if (bareMetal && (targetFromCode || config.runAfterBuild || !config.aot.linkerScript.empty() || !config.aot.board.empty())) {
        config.aot.outputFormat = OutputFormat::Executable;
        if (config.outputPath.empty() || config.outputPath == "a.out") config.outputPath = "app.elf";
    }
    if (config.runAfterBuild && !config.uefi && !config.androidApk && !bareMetal) {
        return std::unexpected("--run works with --target uefi (boots in QEMU) and --target android (installs on a connected phone). Example: oms --target android --run main.oms");
    }
    if (config.uefi) {
        if (config.entry.empty()) config.entry = "efi_main";
        if (config.outputPath.empty() || config.outputPath == "a.out") {
            // <folder of the .oms file>/esp/EFI/BOOT/BOOTX64.EFI, not the folder the compiler was launched from.
            const std::string src = config.mainSourceFile.empty() ? config.filePath : config.mainSourceFile;
            const fs::path base = (src.empty() || src == "-") ? fs::path(".") : fs::path(src).parent_path();
            config.outputPath = (base / "esp" / "EFI" / "BOOT" / "BOOTX64.EFI").generic_string();
        }
        // The manual flow that works uses -O 0; the default (-O 3) is for hosted programs.
        if (!hasFlag(argc, argv, "-O") && !hasFlag(argc, argv, "--optimization-level"))
            config.optimization.level = 0;
    }

    // A debug build steps line by line: -O 0 unless -O was given explicitly.
    if (config.debugInfo && !hasFlag(argc, argv, "-O") && !hasFlag(argc, argv, "--optimization-level"))
        config.optimization.level = 0;

    // Both only inspect the program, whatever mode flag came with them.
    if (SafeRegions::checkEverything() || FixSuggestions::enabled()) config.mode = CompileMode::DryCompile;

    console.setKeepGoing(config.isDryRun());

    // Checking a file from a std platform overlay (the editor does this when it is opened) checks it for
    // that platform: standard/1/platform/linux/... is not Windows code, whatever the host is.
    if (config.isDryRun() && config.targetOS == TargetOS::Auto) {
        std::string path = config.mainSourceFile.empty() ? config.filePath : config.mainSourceFile;
        std::replace(path.begin(), path.end(), '\\', '/');
        if      (path.find("/platform/linux/")   != std::string::npos) config.targetOS = TargetOS::Linux;
        else if (path.find("/platform/android/") != std::string::npos) config.targetOS = TargetOS::Android;
        else if (path.find("/platform/macos/")   != std::string::npos) config.targetOS = TargetOS::MacOS;
    }

    // --emit-wasm, --target wasm and --target-arch wasm32 each mean the same build.
    if (config.aot.outputFormat == OutputFormat::WebAssembly) config.targetOS = TargetOS::WebAssembly;
    if (config.targetOS == TargetOS::WebAssembly && config.targetArch == TargetArch::Auto) config.targetArch = TargetArch::WASM32;
    if (config.targetArch == TargetArch::WASM32 && config.targetOS == TargetOS::Auto) config.targetOS = TargetOS::WebAssembly;

    resolveTargetConfiguration(config);
    if ((config.outputPath.empty() || config.outputPath == "a.out") && config.isAOTMode()) {
        setDefaultOutputPath(config);   // sphere.oms -> sphere.exe (Windows), sphere (Linux), ...
    }
    config.autoConfigureForTarget();
    std::string validationError;
    if (!config.validate(validationError)) OMOGISCRIPT_UNLIKELY {
        return std::unexpected("Invalid combination of options: " + validationError);
    }
    printConfigDebugInfo(config);
    trackResourceUsage(currentStats_);
    return config;
}

Engine::ParseResult Engine::handleDebugArgs(Config& config, std::span<char*>& args) noexcept {
    config.diagnostics.debugMode = true;
    console.enableDebug();
    return ParseResult::Success;
}

Engine::ParseResult Engine::handleTargetArgs(Config& config, std::span<char*>& args) noexcept {
    if (args.empty()) return ParseResult::MissingValue;
    if (args[0] == "--target-arch") {
        config.targetArch = parseTargetArch(args[0]);
        args = args.subspan(1);
    } else if (args[0] == "--target-os") {
        config.targetOS = parseTargetOS(args[0]);
        args = args.subspan(1);
    } else if (args[0] == "--target-triple") {
        auto [arch, os] = parseTargetTriple(args[0]);
        config.targetArch = arch;
        config.targetOS = os;
        args = args.subspan(1);
    }
    return ParseResult::Success;
}

Engine::ParseResult Engine::handleOptimizationArgs(Config& config, std::span<char*>& args) noexcept {
    if (args[0] == "--optimization-level" || args[0] == "-O") {
        if (args.size() < 2) return ParseResult::MissingValue;
        try {
            config.optimization.level = std::stoi(args[1]);
            args = args.subspan(2);
        } catch (...) {
            return ParseResult::InvalidValue;
        }
    } else if (args[0] == "--enable-lto") {
        config.aot.lto.enabled = true;
    } else if (args[0] == "--enable-pgo") {
        config.optimization.pgo.enabled = true;
    } else if (args[0] == "--enable-vectorization") {
        config.optimization.enableVectorization = true;
    } else if (args[0] == "--enable-inlining") {
        config.optimization.enableFunctionInlining = true;
    } else if (args[0] == "--enable-tail-calls") {
        config.optimization.enableTailCallOptimization = true;
    } else if (args[0] == "--fast-math") {
        config.optimization.fastMath = true;
    }
    return ParseResult::Success;
}

Engine::ParseResult Engine::handleRuntimeArgs(Config& config, std::span<char*>& args) noexcept {
    if (args.empty()) return ParseResult::MissingValue;
    if (args[0] == "--gc") {
        config.runtime.gcStrategy = parseGCStrategy(args[0]);
        args = args.subspan(1);
    } else if (args[0] == "--heap-size") {
        auto sizeResult = parseSizeString(args[0]);
        if (!sizeResult) return ParseResult::InvalidValue;
        config.runtime.heapSize = *sizeResult;
        args = args.subspan(1);
    } else if (args[0] == "--stack-size") {
        auto sizeResult = parseSizeString(args[0]);
        if (!sizeResult) return ParseResult::InvalidValue;
        config.runtime.stackSize = *sizeResult;
        args = args.subspan(1);
    }
    return ParseResult::Success;
}

Engine::ParseResult Engine::handleSecurityArgs(Config& config, std::span<char*>& args) noexcept {
    if (args[0] == "--safety") {
        if (args.size() < 2) return ParseResult::MissingValue;
        config.runtime.safetyLevel = parseSafetyLevel(args[1]);
        args = args.subspan(2);
    } else if (args[0] == "--enable-stack-protection") {
        config.security.enableStackProtection = true;
    } else if (args[0] == "--enable-cfi") {
        config.security.enableControlFlowIntegrity = true;
    } else if (args[0] == "--enable-asan") {
        config.security.enableAddressSanitizer = true;
    } else if (args[0] == "--enable-msan") {
        config.security.enableMemorySanitizer = true;
    } else if (args[0] == "--enable-tsan") {
        config.security.enableThreadSanitizer = true;
    } else if (args[0] == "--enable-ubsan") {
        config.security.enableUndefinedBehaviorSanitizer = true;
    } else if (args[0] == "--enable-pic") {
        config.security.enablePositionIndependentCode = true;
    }
    return ParseResult::Success;
}

Engine::ParseResult Engine::handleLinkingArgs(Config& config, std::span<char*>& args) noexcept {
    config.mode = CompileMode::AOT;
    if (args[0] == "--emit-staticlib") {
        config.aot.outputFormat = OutputFormat::StaticLib;
    } else if (args[0] == "--emit-sharedlib") {
        config.aot.outputFormat = OutputFormat::SharedLib;
    } else if (args[0] == "--emit-assembly") {
        config.aot.outputFormat = OutputFormat::Assembly;
    } else if (args[0] == "--emit-ir") {
        config.aot.outputFormat = OutputFormat::LLVM_IR;
    } else if (args[0] == "--emit-object") {
        config.aot.outputFormat = OutputFormat::ObjectFile;
    } else if (args[0] == "--emit-bitcode") {
        config.aot.outputFormat = OutputFormat::Bitcode;
    } else if (args[0] == "--emit-wasm") {
        config.aot.outputFormat = OutputFormat::WebAssembly;
    }
    return ParseResult::Success;
}

}
