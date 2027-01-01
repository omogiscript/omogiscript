# Book tutorial plan

A GitBook tutorial in `docs/book/`, published with GitBook Git Sync (`gitbook-docs.yaml` at the repo root maps the space; `docs/book/.gitbook.yaml` configures it). Keep the space `key` (`book`) unchanged, or GitBook replaces the space.

## Rules

- `docs/guide/OMOGISCRIPT_SYNTAX_GUIDE.md` is the source of truth. Where another document disagrees, follow the guide. If the engine disagrees with the guide, record it as a bug.
- Written for someone who has programmed before but is new to OmogiScript.
- Each chapter teaches one thing, with complete programs that run, and shows their output.
- Every example is run before it is committed. Note the build it was run on.
- Only document what works. Partial features are labelled partial.
- A workaround in an example means a compiler, engine or library gap: fix it or list it in `docs/KNOWN_ISSUES.md`.
- Add a page to `SUMMARY.md` only when it is written.

## Chapters

| # | Chapter | Status |
|---|---|---|
| 1 | What OmogiScript is | written |
| 2 | Install and set up | written |
| 3 | Hello world | written |
| 3b | Your first window (spinning cube) | written |
| 4 | Values, types and operators | written |
| 5 | Control flow | written |
| 6 | Functions and closures | written |
| 7 | Strings | written |
| 8 | Arrays, lists and maps | written |
| 9 | Structs, classes and enums | written |
| 10 | Optionals and error handling | written |
| 11 | Interfaces and generics | written |
| 12 | Memory, ownership and safety checks (`safe` is partial) | written |
| 13 | Modules and packages | written |
| 14 | Project: a command-line tool | planned |
| 15 | Project: a web server with SQLite | planned |
| 16 | Project: drawing with Canvas | planned |
| 17 | Project: a GUI app | planned |
| 18 | Calling C libraries | planned |
| 19 | Other targets: Windows, Linux, Android, WASM | planned |
| 20 | Bare metal and UEFI | planned |
| A | Reference: CLI, standard library, troubleshooting | planned |

## Sources

`docs/guide/` (especially `TUTORIAL.md` and `OMOGISCRIPT_SYNTAX_GUIDE.md`), `examples/`, `docs/KNOWN_ISSUES.md`.
