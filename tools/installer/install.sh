#!/bin/sh
# Installs the newest OmogiScript build (nightlies included) for Linux x86_64.
set -eu

# Libraries oms needs, plus gcc/g++ for native builds (--make).
install_deps() {
    pkgs="libcurl4t64 libxml2 libglfw3 libgl1 libvulkan1 libshaderc1 libwebp7 gcc g++"
    if ! command -v apt-get >/dev/null; then
        echo "Not an apt system. Please install the equivalents of: $pkgs"
        return
    fi
    missing=""
    for p in $pkgs; do
        dpkg-query -W -f='${Status}' "$p" 2>/dev/null | grep -q "ok installed" || missing="$missing $p"
    done
    [ -n "$missing" ] || return 0
    sudo=""
    [ "$(id -u)" = 0 ] || sudo="sudo"
    echo "Installing required packages:$missing"
    { $sudo apt-get update -qq </dev/null && $sudo apt-get install -y -qq $missing </dev/null; } ||
        echo "Could not install packages. Run: sudo apt-get install$missing"
}

main() {
    repo=omogiscript/omogiscript
    dest="${OMS_HOME:-$HOME/.local/share/omogiscript}"
    bin="$HOME/.local/bin"
    die() { echo "error: $*" >&2; exit 1; }

    [ "$(uname -s)-$(uname -m)" = "Linux-x86_64" ] || die "only Linux x86_64 has a prebuilt release"
    for c in curl tar sha256sum; do command -v $c >/dev/null || die "please install $c first"; done

    tag=$(curl -fsSL "https://github.com/$repo/releases.atom" |
        sed -n 's|.*/releases/tag/\([^"]*\)".*|\1|p' | head -n 1)
    [ -n "$tag" ] || die "could not find a release"
    name="omogiscript-$tag-linux-x86_64"
    url="https://github.com/$repo/releases/download/$tag"

    tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
    echo "Downloading $tag..."
    curl -fL --progress-bar -o "$tmp/$name.tar.gz" "$url/$name.tar.gz"
    curl -fsSL -o "$tmp/SHA256SUMS.txt" "$url/SHA256SUMS.txt"
    (cd "$tmp" && grep -F "$name.tar.gz" SHA256SUMS.txt | sha256sum -c -) || die "checksum failed"
    tar -xzf "$tmp/$name.tar.gz" -C "$tmp"

    if [ -e "$dest" ] && [ ! -f "$dest/version.json" ]; then
        die "$dest exists and is not an OmogiScript install"
    fi
    mkdir -p "$(dirname "$dest")" "$bin"
    rm -rf "$dest"
    mv "$tmp/$name" "$dest"

    install_deps

    # A wrapper, so older builds also find the standard library.
    rm -f "$bin/oms"
    printf '#!/bin/sh\nOMOGISCRIPT_ROOT="%s" exec "%s/oms" "$@"\n' "$dest" "$dest" > "$bin/oms"
    chmod +x "$bin/oms"

    case ":$PATH:" in
        *":$bin:"*) ;;
        *)  case "${SHELL:-}" in */zsh) rc="$HOME/.zshrc" ;; *) rc="$HOME/.bashrc" ;; esac
            echo "export PATH=\"$bin:\$PATH\" # added by OmogiScript" >> "$rc"
            echo "Added $bin to PATH. Open a new terminal to use oms." ;;
    esac

    printf 'module Console = import "standard/1/Console.oms";\nfunction main() => int { Console.println("OmogiScript works"); return 0; }\n' > "$tmp/hello.oms"
    if ! (cd "$tmp" && "$bin/oms" hello.oms); then
        echo "Installed, but the test program failed. See the messages above."
        exit 1
    fi
}

main "$@"
