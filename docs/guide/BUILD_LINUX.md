# Building OmogiScript on Linux

Tested on Ubuntu 24.04, x86_64, g++ 13. Other distributions need the equivalent packages and are untested.

## 1. Install packages

```bash
sudo apt-get update
sudo apt-get install -y build-essential git curl unzip zstd \
    libcurl4-openssl-dev libxml2-dev libquadmath0 \
    libglfw3-dev libgl-dev libvulkan1 libshaderc1 libwebp-dev
```

## 2. Build

```bash
git clone https://github.com/omogiscript/omogiscript.git
cd omogiscript
tools/linux/build.sh
```

The script downloads LLVM 23 and libclang (used to read C headers in `extern` blocks) into `~/.cache/omogiscript` (set `OMOGISCRIPT_CACHE` to change it), builds the
helper libraries (`libstb.so`, `liblunasvg.so`, `libomwebp.so`) and then the engine at `bin/linux/oms`.
Each compile job needs about 1.5 GB of RAM; the default is 2 jobs (`JOBS=4 tools/linux/build.sh`).

## 3. Run and export

```bash
bin/linux/oms examples/graphics/tasks.oms                        # run
mkdir -p dist
bin/linux/oms --make -o dist/tasks examples/graphics/tasks.oms   # export (options go before the .oms file)
```

Ship the whole `dist/` folder: the program loads the `.so` files beside it. The other machine also needs:

```bash
sudo apt-get install -y libglfw3 libgl1 libvulkan1 libshaderc1 libwebp7
```

## Limits

- The engine binary points at the LLVM folder it was built with, so it is not yet a portable download.
- Threads, networking, files, processes, dialogs and the native libraries have Linux bindings, but most are not yet
  tested. File dialogs need `zenity` or `kdialog`. `Ui/WinFrame` does nothing on Linux.
- Libraries not built by `build-deps.sh` (OpenSSL 3, curl, SQLite, zlib, OpenAL, FFmpeg) come from the system.
  FFmpeg bindings need FFmpeg 9. `omvideo` is built only when the FFmpeg development packages are installed.
- Canvas was checked with the OpenGL backend under a virtual X display (software GL), not on real hardware,
  Wayland or the Vulkan backend.

## 4. Make the download (tarball)

After `tools/linux/build.sh`:

```bash
tools/linux/package.sh 0.0.1      # writes dist/omogiscript-0.0.1-linux-x86_64.tar.gz
```

The tarball holds the engine, LLVM (`lib/`), `standard/`, `examples/` and the helper libraries, so the
other machine needs neither LLVM nor the source. It does need:

```bash
sudo apt-get install -y libcurl4t64 libxml2 libglfw3 libgl1 libvulkan1 libshaderc1 libwebp7
sudo apt-get install -y gcc g++    # only for `--make`
```

```bash
tar -xzf omogiscript-0.0.1-linux-x86_64.tar.gz
cd omogiscript-0.0.1-linux-x86_64
./oms examples/graphics/tasks.oms
```

Build the tarball on the oldest Ubuntu you want to support (it needs that release's glibc or newer).