#!/usr/bin/env bash
# Makes dist/omogiscript-<version>-linux-x86_64.tar.gz from a finished tools/linux/build.sh.
#   tools/linux/package.sh 0.0.1
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
VERSION=${1:?usage: tools/linux/package.sh <version>}
ENGINE=$ROOT/bin/linux/oms
[ -x "$ENGINE" ] || { echo "build first: tools/linux/build.sh"; exit 1; }

NAME=omogiscript-$VERSION-linux-x86_64
OUT=$(mktemp -d)/$NAME          # a new staging folder each time
mkdir -p "$OUT/lib" "$ROOT/dist"

cp "$ENGINE" "$OUT/oms"
cp -r "$ROOT/standard" "$ROOT/examples" "$OUT/"
cp "$ROOT/LICENSE" "$ROOT/README.md" "$ROOT/THIRD_PARTY.md" "$ROOT/CHANGELOG.md" "$OUT/"
for so in stb/bin/libstb.so lunasvg/bin/liblunasvg.so webp/bin/libomwebp.so miniaudio/libminiaudio.so; do
    mkdir -p "$OUT/dependencies/$(dirname "$so")"
    cp "$ROOT/dependencies/$so" "$OUT/dependencies/$so"
done

# LLVM and what it needs, taken from wherever the engine resolves them now (not the system's own copies).
ldd "$ENGINE" | awk '$2 == "=>" && $3 !~ /^\/(usr\/)?lib/ { print $1, $3 }' | while read -r name path; do
    cp -L "$path" "$OUT/lib/$name"
done
compgen -G "$OUT/lib/libLLVM*" >/dev/null || { echo "libLLVM was not collected"; exit 1; }

# libclang is loaded at run time, so ldd does not list it: copy it, its C++ library and clang's own headers.
LLVM_ROOT=${LLVM_ROOT:-${OMOGISCRIPT_CACHE:-$HOME/.cache/omogiscript}/llvm-23.1.7}
cp -L "$LLVM_ROOT/lib/libclang.so" "$OUT/lib/libclang.so"
cp -L "$LLVM_ROOT/lib/libclang-cpp.so.23.1" "$OUT/lib/"
mkdir -p "$OUT/toolchain/lib/clang/23"
cp -r "$LLVM_ROOT/lib/clang/23/include" "$OUT/toolchain/lib/clang/23/"

# omsgrep is an OmogiScript program: build it with the engine just built.
OMOGISCRIPT_ROOT=$ROOT "$ENGINE" --no-cache --make -o "$OUT/omsgrep" "$ROOT/examples/programs/omsgrep/main.oms"
[ -x "$OUT/omsgrep" ] || { echo "omsgrep was not built"; exit 1; }

printf '{ "tag": "%s" }\n' "$VERSION" > "$OUT/version.json"
g++ -std=c++17 -O2 -static-libstdc++ -static-libgcc -o "$OUT/oms-update" "$ROOT/tools/update/oms_update.cpp"
(cd "$OUT" && find . ! -type d | sed 's|^\./||' > files.txt)
tar -czf "$ROOT/dist/$NAME.tar.gz" -C "$(dirname "$OUT")" "$NAME"
ls -lh "$ROOT/dist/$NAME.tar.gz"
