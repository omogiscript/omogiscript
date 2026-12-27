# Installing OmogiScript

**Prebuilt (Windows x64 and Linux x86_64).** Download from [Releases](https://github.com/omogiscript/omogiscript/releases). Builds marked "Pre-release" are nightlies. Under "Assets", pick `omogiscript-<tag>-linux-x86_64.tar.gz` or `omogiscript-<tag>-windows-x64.zip`, plus `SHA256SUMS.txt`.

### Linux

Tested on Ubuntu 24.04. You need glibc 2.38 or newer (check with `ldd --version`), so Ubuntu 22.04 and Debian 12 are too old. Other distributions are untested.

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

**Android (arm64).** `oms --target android --run file.oms` builds a debug APK, installs it with adb and starts it; `oms --setup android` finds or installs the SDK and NDK pieces. The standard library has Android overlays for windows, input, threads, files, audio and OpenGL ES. 

Working on Android: the whole emulator suite, touch, rotation, the on-screen keyboard, storage, audio, threads, and 2D and 3D graphics. So far only arm64 on a single device has been tried.

 Details: [syntax guide, section 2](OMOGISCRIPT_SYNTAX_GUIDE.md).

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

## Uninstalling

`oms uninstall` removes the installed files. `oms uninstall --purge` also removes the build cache and, on Windows, the Android SDK that `oms` set up.

To build from source, see the [build guide](BUILD.md).
