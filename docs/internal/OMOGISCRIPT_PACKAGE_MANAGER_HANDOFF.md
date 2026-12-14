<!-- C:\dev\omogiscript\omogiscript\docs\internal\OMOGISCRIPT_PACKAGE_MANAGER_HANDOFF.md -->
# OmogiScript package manager handoff (v34, 2026-12-10)

## Rules
- Keep this file current and SHORT: edit in place, no history log; bump the version.
- Claude can't build or run OmogiScript on Windows. The author builds and pastes output.
- "Verified" only with pasted output. Put a path comment at the top of delivered files.
- Repo `C:\dev\omogiscript\omogiscript`; exe `bin\Release-windows-x86_64\Osengine.exe` (`os` in docs).
- Build: `premake5 gmake` then `make config=release -j7`. User docs: `docs\guide\PACKAGES.md`.

## Files
| File | Holds |
|---|---|
| `src/PkgCli.cpp`, `include/omogiscript/PkgCli.h` | `os pkg` commands (hooked in `Engine.cpp parseArguments`) |
| `src/PkgFetch.cpp`, `include/omogiscript/PkgFetch.h` | https (libcurl), tar.gz (zlib), store, tree hash |
| `src/Modules/ModuleResolver.cpp` (+ `.h`) | import resolution |
| `src/Modules/PackageManifest.cpp` | `omogi.json` (JSONC) reader |
| `src/Modules/Lockfile.cpp` | `omogi.lock.json` read/write |
| `src/Parser/ParseModulesAndImports.cpp` | import syntax |
| `premake5.lua`, `tools/scripts/get_zlib.ps1` | zlib static lib in `dependencies/zlib`; libcurl DLL from `dependencies/libcurl/lib/dll-release-x64` |
| `src/Parser/ParseFunctions.cpp` | `extern` parsing; `resolvePackagePath` |
| `tests/probes/pkg/` | probes pk01-pk15 (`run_probes.ps1 -Path .\pkg -ShowOutput`) |

## Design decisions
- Preferred syntax `module X = import "name"`; `import name` stays (JS homage). Tool output suggests the former. `module X = import {..} from "json2"` binds `X.parse` and `parse`.
- Resolution: `std`/`standard` names are reserved; `./`, `../`, absolute = file only; unquoted = own package, then dependencies; other quoted = package/dependency, else local file, and both matching is an error.
- Strict visibility: a package sees itself and its direct dependencies. File search stops at the package root. Package entry is `src/mod.oms` (`main` ignored).
- Two folders with one `name@version` = error, except two downloaded ones (later ones get `+2`).
- Quoted `"owner/repo"` resolves to that GitHub dependency.
- Ranges `@^x.y.z`/`@~x.y.z` stored as `version` beside `url`; `update` (alias optional) stays inside; no solver.
- Per-project only: downloads go to `<project>/.omogi/packages/<hash32>/`. No registry server; publishing = pushing a git tag. git needed only for `publish`.
- `publish` offers (y/N each) to `git init`, install `gh` (winget), sign in and create a public repo. No tokens handled by `os`.
- Path deps: hash = omogi.json + src/** + native/** (CRLF as LF, binaries as is), checked only by `install --locked`. Url deps: hash = all unpacked files, checked on every load. No install scripts.
- Native files ship inside the package (`native/` by convention); relative `extern` paths resolve from the declaring file, then the package root.
- Downloaded packages need a top-level `omogi.json` and cannot use path deps.

## Commands
Aliases: `os pckg`; `os i`/`os install` (with a spec = add; `add github:...` may omit the alias). Written, not run.
`init [name] [--lib]`, `add <alias> --path|--url|github:user/repo[@tag]`, `remove`, `update <alias> [tag]`, `install [--locked]`, `tree`, `publish [patch|minor|major|x.y.z] [--dry-run]`

## Status
**Verified on Windows:** path deps, lockfile and `--locked`, `publish` (first, patch, minor), GitHub add/run/`update`, version ranges (`^`, `~`, new range via `update <alias> "^x"`, `update` with no alias, no-match error leaves `omogi.json` alone), lockfile refreshed by `add`/`remove`, `init --lib`, native header + DLL package (`0m0g1/cadd`), `"owner/repo"` import, `os i`, `os pckg`, probes pk01-pk15 pass.

**Written, not verified on Windows:** comment-keeping `saveManifest` (PkgCli.cpp; `.bak` only on fallback), one identity per file in ModuleResolver.cpp (path import of `<pkg>/src/x.oms` = package import; loader checked: cache keyed by `registryKey()`, nothing special-cases `"path"` except the key hash), private GitHub repos via `gh api` fallback in PkgFetch.cpp (tarball + tag list; tested only against a fake `gh`), same-named downloaded packages, `publish`'s `git init` step. `PACKAGES.md` has the quick start and "not supported" list.

## Next
1. Author: build, run the comment test and the double-load repro, rerun probes.
2. Test private repos: one private repo with `gh` signed in, one without `gh auth`, one without `gh` installed.
3. Then tag v1: announce with a GitHub topic convention (e.g. `omogiscript-package`) and a curated list; no registry yet.

## Known gaps
- `devDependencies` not resolved; registry and plain git sources unsupported; no solver across packages.
- Native: no per-platform manifest or build step; an absolute static-library path containing "mac"/"win" may be misclassified in header blocks.
- `omogi.json` edits keep comments, except when the file is not shaped as expected (full rewrite, `.bak` saved); a comment above a removed dependency stays.
- `module X = import * from "f"` does not bind `X.` if `f` declares no module.