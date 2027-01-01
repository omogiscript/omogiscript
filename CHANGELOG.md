# OmogiScript changelog (history moved out of the syntax guide)

Newest first. Extracted unchanged from the v0 syntax guide; probe ids (T01, C25b, ...) refer to `tests/probes`.

**Changed 2027-01-01**
- `--target wasm` / `--emit-wasm` now produce a working `.wasm` (it was an empty file). wasm32 with WASI preview 1, linked with wasi-sdk; `oms --setup wasm` installs it.
- Code: `src/Backends/llvm/WasmTarget.cpp`; `tools/wasm/run.mjs` runs the result under Node.

**Changed 2026-12-29**
- riscv32: `interrupt function` (machine mode) and `zicsr`/`zifencei` enabled; timer and RP2350 driver examples (not yet built or run).
- `board` blocks: `header:` and `uf2:` fields; `--board` implies riscv32; `oms` writes `.uf2` files itself.
- VS Code: `board` / `target` highlighting and snippets, and "Build UF2 for a board".
- Syntax guide §14 documents `target` blocks and boards.

**Changed 2026-12-15**
- Build output layout: inside a project (a folder with `omogi.json`), builds go to `bin/<Config>-<os>-<arch>/` (e.g. `bin/Release-windows-x86_64/`) with the DLLs copied next to the executable, and temporary object files go to `bin-int/<Config>-<os>-<arch>/`. `--target android` writes the APK to `bin/<Config>-android-arm64/` and its staging files to `bin-int/`. Config is `Debug` for `-g` or `-O 0`, else `Release`. Loose `.oms` files outside a project keep the old layout.
- `oms pkg init` now writes a `.gitignore` for programs as well as libraries (bin, bin-int, build, esp, .oscache, .omogiscript logs, .omogi, `*.log`, `*.o`, `*.obj`, `*.pdb`, `*.apk`, ...). A build inside a project with no `.gitignore` creates one.
- New `oms pkg gitignore [--check]`: appends whatever patterns the project's `.gitignore` is missing (existing lines are untouched; `/bin-int` and `bin-int/` count as the same). `--check` only reports and exits 1 when something is missing.
- Code: `src/Driver/ProjectLayout.cpp` holds the layout paths and the ignore list (`recommendedIgnoreEntries()`).

**Changed 2026-12-14**
- Classes: `super.method()` and `super.field`. `super` is no longer a reserved word at the lexer.
- Interfaces: `interface B : A, C`.
- Verified on Linux (JIT and AOT for the new probes); 3 `safe` probes (s12e, s16k, s16l) do not match their expectations.

**Changed 2026-12-13, later**
- Android: apps are now compiled for API 29 (was 24), fixing `unable to find library -laaudio`.
- `standard/1/Test.oms`: removed a stray copy of the Text base64 helpers that failed with `Callable 'isSpace' not found`.
- Omogi Emu: each core lists its file types; the Open ROM dialog now offers N64 files, folder scans accept PlayStation disc images, and N64 games are labelled N64.
- Docs: the syntax guide covers Android API level and screen behaviour, the debug log options and reserved words. Not run.

**Changed 2026-12-13** (documentation, tooling and repository fixes; no compiler behaviour changed)
- Version is now 0.0.1 everywhere (`Engine::VERSION`, the installer scripts, README). It was 1.0.0 in the engine and 0.1.0 in the README and installer.
- Fixed: `tools/installer/build-installer.ps1` passed ISCC a path that does not exist (the installer script path with an extra `tools` folder in front). A bad search-and-replace had put that extra `tools` folder in front of the words "scripts", "installer" and "resources" in 27 files (docs, comments, strings in `examples/graphics/osbrowser`); `tools/scripts/fix-mangled-paths.py` repairs them.
- Docs: the syntax guide now matches the source on import path resolution (launch folder, then the importing file's folder and its parents), stored templates (heap block, not the rotating buffers), the `move(a) function(...)` expression form, the bundled dependencies, and the `--safety-check` lint; the bug list statuses were reconciled; the README was brought up to date.

**Changed 2026-12-11**
- `opt ?? fallback` now compiles for `T?` (it lowers to `.valueOr`); it used to fail with "The object having members should be named" and a cascade of follow-up errors. A non-optional left side is a type error. [test 2026-12-11]
- Fixed: `MemberAccess` no longer reports "The object having members should be named" (with no file span) for an object that is an expression, such as the chained `"[" + a + "] [" + b + "]"`.
- Fixed: `let s = Str.String("text")` picked `constructor(a: Arena*)` instead of `constructor(src: char*)` (every pointer is `ptr` in LLVM, so overloads of pointer parameters looked identical to codegen), leaving an empty string and a garbage arena. The call's bound constructor is now passed to codegen. [test 2026-12-11]
- Changed: `"text" + number` (either order) is a compile error with a hint to use a template; it used to move the pointer and print nothing. Real `char*` variables keep pointer arithmetic.

**Changed 2026-12-04, latest** (compiler patches 1-22, probe rounds 3-6)
- Fixed and probe-confirmed: unsigned widening (BUG-001); C-style promotion of narrow integers (BUG-002); literals no longer truncated in comparisons (BUG-003); `char = -3` internal error (BUG-006); constrained-generic inference (BUG-008); `packed` generic instances (BUG-009); module function as a value (BUG-013); class constructor crash (BUG-015). Their workarounds are no longer needed.
- Newly working: struct constructors apply field defaults; class literals; `constructor() = default;` and `const` class members parse.
- Still broken: `let x: T;` on a class, or on a struct with a constructor, leaves defaulted fields at 0 (BUG-011; patch 23 untested).
- BUG-014 (`include` vs `import` paths) closed: not a bug.
- All of this needs an engine rebuilt with the patches.

**Changed 2026-12-04, earlier** (probe rounds 1 and 2; `tests/probes`, 149 probes)
- New tag **[bug]**: probe-confirmed compiler defect or silent footgun. Do not write code that depends on it; use the stated workaround.
- `[?]` now means only "unverified or open": do not rely on it. Everything previously tagged `[?]` that a probe confirmed is now `[test]`.
- Confirmed working: `switch` on `char*`; negative and hex enum values; bodiless prototypes; `align(N)` at run time; both `volatile_*` declaration forms; `volatile` variable, pointer, `volatile let` and intrinsics, all with `load volatile` / `store volatile` in `-O 2` IR; non-generic `packed`; constrained generics with explicit type arguments; an unqualified `import { f }` / `import *` name used as a fn value; explicit `as` casts on narrow unsigned values.
- Corrected: uncalled non-generic code IS checked (uncalled generics are not); module-qualified fn as a value fails in general (`M.f`, `H.f`), not only as an HTTP handler.
- By design [author, 2026-12-04]: only `class` has inheritance and access modifiers; a `struct` is a simple all-public class. `struct D : Base` and a modifier inside a struct body are errors on purpose.
- New [bug] entries: implicit widening of unsigned locals/params sign-extends; narrow-unsigned arithmetic wraps at the narrow width; literals truncated to the variable's width in comparisons and arithmetic; constrained-generic inference; `packed` ignored for generic instances; classes do not inherit members and ignore field defaults; return-only overloads accepted (last wins); `char = -3` is an internal compiler error.
- Bugs and limitations, with repros and fix hints, now live in `OMOGISCRIPT_BUGS_AND_LIMITATIONS.md` (BUG-/LIM- ids).
- Silent truncation is fully mapped in §3. IR is dumped with `--emit-ir -O 2 -o f.ll file.oms` (§12b).

**Changed 2026-12-04, before that**
- `volatile` now resolves in types: `volatile u32*` (pointer-only in a type; every load/store through it is volatile). On a plain variable the qualifier belongs to the variable: `let x: volatile u32 = 0;`. Anywhere else (parameter, return type, field of non-pointer type) it is a type error. Compile-checked [test 2026-12-04, `k_volatile_ptr.oms`, `k_volatile_var.oms`]; `-O 2` IR still unchecked.
- `volatile_load_*` / `volatile_store_*` are intrinsics and must be DECLARED before use (`intrinsic fn ...`); without a declaration the call is `Callable not found`.
- `packed` generic structs work [author]; the "not supported" note is gone. (Contradicted by probe C20 in an earlier revision: `sizeof(Box<u32>)` is 8, not 5.)
- `align(3)` is rejected with one clear syntax error [test 2026-12-04, `k_neg_align.oms`]; the redundant second "Failed to parse statement" is gone.

**Changed 2026-12-03** (round3 + syntax_probe)
- Global initialisers: `int` const/var widens to `i64`/`f64`, u32 const works, function call and top-level assignment work, init order is file order. The old "type error" note is gone.
- Bare member names of a plain `enum` resolve (`let x: int = Run;`); enum ==/!=/`as int`/explicit values, `switch (o as int)` and const case labels work.
- Casting `&&`/`||` results works for bool and int operands; precedence table fully probe-confirmed.
- `main(argc, argv)` with extra args confirmed; file-level code with no `main()` runs.
- Out-of-bounds read/write: unguarded, no adjacent-global corruption (informational only).
- fn-pointer tables (global, local, struct field, paren form), `T&`/`T*` params and pointer arithmetic confirmed.
- Nested-fn capture is still the one open gap (t04a); parameter workaround confirmed (t04b). By-design notes kept (32-bit shift in a larger expr, no fall-through).
- §14 pruned to what is still open; two new `[?]` items (bare enum case labels, duplicate member names across plain enums).