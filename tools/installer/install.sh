#!/bin/sh
# Installs the newest OmogiScript build (nightlies included) for Linux x86_64.
set -eu

# Libraries oms needs, plus gcc/g++ for native builds (--make).
install_deps() {
    sudo=""
    [ "$(id -u)" = 0 ] || sudo="sudo"
    # Ubuntu 25.10+ renamed libxml2 to libxml2-16.
    xml=libxml2
    if command -v apt-cache >/dev/null && apt-cache show libxml2-16 >/dev/null 2>&1; then xml=libxml2-16; fi
    pkgs="libcurl4t64 $xml libglfw3 libgl1 libvulkan1 libshaderc1 libwebp7 gcc g++ libc6-dev"
    if ! command -v apt-get >/dev/null; then
        echo "Not an apt system. Please install the equivalents of: $pkgs"
        return
    fi
    missing=""
    for p in $pkgs; do
        dpkg-query -W -f='${Status}' "$p" 2>/dev/null | grep -q "ok installed" || missing="$missing $p"
    done
    [ -n "$missing" ] || return 0
    echo "Installing required packages:$missing"
    [ -z "$sudo" ] || echo "sudo may ask for your password to install them."
    # apt and dpkg are chatty even with -qq, so keep their output in a log and show it only on failure.
    log=$(mktemp)
    if { $sudo env DEBIAN_FRONTEND=noninteractive apt-get update -qq &&
         $sudo env DEBIAN_FRONTEND=noninteractive apt-get install -y -qq $missing; } </dev/null >"$log" 2>&1; then
        rm -f "$log"
    else
        tail -n 20 "$log"
        echo "Could not install packages (full log: $log). Run: sudo apt-get install$missing"
    fi
}

main() {
    repo=omogiscript/omogiscript
    dest="${OMS_HOME:-$HOME/.local/share/omogiscript}"
    bin="$HOME/.local/bin"
    die() { echo "error: $*" >&2; exit 1; }

    [ "$(uname -s)-$(uname -m)" = "Linux-x86_64" ] || die "only Linux x86_64 has a prebuilt release"
    for c in curl tar sha256sum; do command -v $c >/dev/null || die "please install $c first"; done

    # The newest release by publish time: several nightlies can share a date, so neither names nor list order do.
    tag=$(curl -fsSL "https://api.github.com/repos/$repo/releases?per_page=30" 2>/dev/null | tr ',' '\n' |
        awk -F'"' '$2 == "tag_name" { tag = $4 } $2 == "published_at" && tag != "" { print $4, tag; tag = "" }' |
        sort -r | awk 'NR == 1 { print $2 }') || tag=""
    # The API limits anonymous requests; the feed does not.
    [ -n "$tag" ] || tag=$(curl -fsSL "https://github.com/$repo/releases.atom" |
        awk -F'[<>]' '/<updated>/ { at = $3 }
            match($0, /\/releases\/tag\/[^"]*/) { print at, substr($0, RSTART + 14, RLENGTH - 14) }' |
        sort -r | awk 'NR == 1 { print $2 }')
    [ -n "$tag" ] || die "could not find a release"
    name="omogiscript-$tag-linux-x86_64"
    url="https://github.com/$repo/releases/download/$tag"

    tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
    echo "Downloading $tag..."
    curl -fsSL -o "$tmp/$name.tar.gz" "$url/$name.tar.gz"
    curl -fsSL -o "$tmp/SHA256SUMS.txt" "$url/SHA256SUMS.txt"
    (cd "$tmp" && grep -F "$name.tar.gz" SHA256SUMS.txt | sha256sum -c - >/dev/null) || die "checksum failed"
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
            added=1 ;;
    esac

    printf 'module Console = import "standard/1/Console.oms";\nfunction main() => int { Console.println("OmogiScript works"); return 0; }\n' > "$tmp/hello.oms"
    if ! (cd "$tmp" && "$bin/oms" hello.oms); then
        echo "Installed, but the test program failed. See the messages above."
        exit 1
    fi
    echo "Installed $tag."
    case $tag in nightly-*)
        echo "This is a nightly build: expect changes and some bugs."
        echo 'Run "oms update" to get the latest fixes and features.' ;;
    esac
    [ -z "${added:-}" ] || echo "Added $bin to PATH. Open a new terminal to use oms."
}

main "$@"