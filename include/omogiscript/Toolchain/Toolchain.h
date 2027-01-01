// include/omogiscript/Toolchain/Toolchain.h
//
// Finds (and, with --setup, installs) the external tools a non-host target needs.
// Nothing here knows about the compiler; it only deals with files, versions and processes.
//
// RULE: a missing or broken tool must not stop the user. Offer to install it, then carry on with the same
// command. Fail only if they decline, the install fails or there is no terminal; then print how to install it.
//
// Android needs: an NDK (clang + system stubs), build-tools (aapt2, apksigner.jar), a platform
// (android.jar) and a JDK 17+ (apksigner and sdkmanager are Java programs).
#pragma once
#include <filesystem>
#include <iosfwd>
#include <string>
#include <vector>

namespace Omogiscript::Toolchain {

using Path = std::filesystem::path;

enum class AndroidAbi { Arm64, Arm32, X86_64, X86_32 };
const char* abiDirName(AndroidAbi abi);   // "arm64-v8a", "armeabi-v7a", "x86_64", "x86"
const char* abiTriple(AndroidAbi abi);    // "aarch64-linux-android", "armv7a-linux-androideabi", ...

// "windows-x86_64", "linux-x86_64" or "darwin-x86_64": the folder name the NDK uses for this host.
std::string hostNdkTag();

// The versions `--setup android` installs. Changing a pin here is the only edit needed to move
// the whole toolchain forward; anything newer that is already installed is still accepted.
struct AndroidPins {
    int minApi = 29;                 // NDK API level and android:minSdkVersion (AAudio needs 26, native TLS 29)
    int targetApi = 35;              // android:targetSdkVersion
    std::string ndk = "27.3.13750724";        // NDK r27d (LTS)
    std::string buildTools = "35.0.0";
    std::string platform = "android-35";
    int minNdkMajor = 25;            // older NDKs are ignored
    int minJavaMajor = 17;
    int jdkMajor = 21;               // the Temurin JDK --setup downloads when none is found
};
const AndroidPins& androidPins();

struct Component {
    Path path;
    std::string version;
    std::string origin;              // where it was found: "ANDROID_HOME", "bundled", ...
    bool found() const { return !path.empty(); }
};

// Where to look. All members are optional.
struct Locations {
    Path bundledDir;     // <engine>/dependencies/toolchain; --setup installs under <bundledDir>/android
    Path explicitSdk;    // an Android SDK root given on the command line
    Path explicitNdk;    // --toolchain: an NDK root (an SDK root containing ndk/ also works)
};

// <OMOGISCRIPT_TOOLCHAIN_DIR> | <engineRoot>/dependencies/toolchain | <exeDir>/toolchain
Path defaultBundledDir(const Path& engineRoot, const Path& exeDir);

struct AndroidToolchain {
    Component ndk;            // path = NDK root
    Component buildTools;     // path = build-tools/<version>
    Component platform;       // path = android.jar
    Component java;           // path = java executable
    Component cmdlineTools;   // path = sdkmanager script (only needed to install things)
    Component platformTools;  // path = adb (optional)
    std::vector<std::string> notes;   // e.g. "ignored NDK 21.4 (older than r25)"

    Path aapt2() const;
    Path apksignerJar() const;
    Path keytool() const;
    Path ndkBin() const;
    Path ndkSysroot() const;
    Path ndkClang(AndroidAbi abi, int api) const;   // the NDK's per-ABI clang wrapper
    Path nativeAppGlueDir() const;                  // android_native_app_glue.{c,h}

    bool ready() const { return ndk.found() && buildTools.found() && platform.found() && java.found(); }
    std::vector<std::string> missing() const;       // human-readable names of absent required parts
};

AndroidToolchain locateAndroid(const Locations& loc);
std::string describeAndroid(const AndroidToolchain& tc);

struct SetupOptions {
    Path installRoot;            // SDK root to install into (default <bundledDir>/android/sdk)
    bool acceptLicenses = false; // --accept-licenses: do not prompt
    bool statusOnly = false;     // --setup android --status
};

// 0 = ready, 1 = still incomplete (status only), 2 = JDK missing and could not be installed, 3 = declined,
// 4 = download/extract failed, 5 = sdkmanager failed.
int setupAndroid(const Locations& loc, const SetupOptions& opt, std::ostream& out, std::istream& in);

// The Zig used as a fallback C++ linker on Linux x86_64 (run as `zig c++`).
Path zigPath(const Path& bundledDir);

// Installs it under bundledDir, asking first unless assumeYes. 0 = ready, 1 = not installed
// (status only), 3 = declined or cannot ask, 4 = download/verify/extract failed.
int setupLinux(const Path& bundledDir, bool assumeYes, bool statusOnly, std::ostream& out, std::istream& in);

// llvm-mingw (libclang, clang++ and MinGW headers), used to bind C++ headers on Windows x86_64.
Path llvmMingwPath(const Path& bundledDir);

// Installs it under bundledDir, asking first unless assumeYes. 0 = ready, 3 = declined or cannot ask,
// 4 = not available on this host, or download/verify/extract failed.
// Path of ld.lld or qemu-system-riscv32, offering to install it when missing. Empty if still unavailable.
std::string riscvTool(const std::string& tool, const Path& bundledDir, std::ostream& out, std::istream& in);

// The wasi-sdk used to link WebAssembly: `explicitDir` (--toolchain), then $WASI_SDK_PATH, then the one
// under bundledDir, offering to install it when missing. Empty if still unavailable.
std::string wasiSdk(const Path& explicitDir, const Path& bundledDir, std::ostream& out, std::istream& in);

// Downloads wasi-sdk under bundledDir, asking first unless assumeYes. Same return codes as setupLinux.
int setupWasm(const Path& bundledDir, bool assumeYes, bool statusOnly, std::ostream& out, std::istream& in);

// `needs` is the file in llvm-mingw's bin folder that the caller is after.
int setupCpp(const Path& bundledDir, bool assumeYes, std::ostream& out, std::istream& in,
             const std::string& needs = "libclang.dll");

// Streaming SHA-256 of a file as lowercase hex; empty string and `error` set on failure.
std::string sha256File(const Path& file, std::string& error);

// Version ordering used throughout: "35.0.0" > "34.0.0", "35.0.0" > "35.0.0-rc1", "27.10" > "27.9".
bool versionLess(const std::string& a, const std::string& b);

} // namespace Omogiscript::Toolchain