# Known issues

Problems reproduced on 2026-12-26 with the Linux JIT. Delete an entry when it is fixed.

## Silent wrong behaviour

**Using a `Unique<T>` after `take()` ends the program without a message** (exit code 0, the rest does not run).

```
let a = M.Unique<R>(new R());
let p = a.take();
C.println(`${a.get().v}`);
```

**An `i8` / `i16` sum inside `?:` is cut without an error**, even in `safe`.

```
let a: i8 = 100;
let r: i8 = c ? a + a : a;   // -56
```

**`: private B` is ignored.** The base's public members stay reachable from outside.

```
class A { public x: int = 7; }
class B : private A { }
C.println(`${new B().x}`);   // prints 7
```

**`w.lock().get()` leaks a reference.** The count stays one too high, so the object is never freed.

```
let s = M.Shared<R>(new R());
let w = M.Weak<R>();
w.watch(s);
w.lock().get();
C.println(`${s.useCount()}`);   // 2, should be 1
```

## Errors on code that should work

**`nullptr` cannot be passed to an `fn(...)` parameter.**

```
function run(g: fn(int) => int) => int { return 1; }
run(nullptr);
```

**A struct cannot be printed directly.**

```
struct S { x: int; }
C.println(S());
```

**`a += n` fails when `a` is `i8` and `n` is an `int` variable.** Write `a += n as i8`.

**Three ownership tests do not compile** (`o05`, `o08`, `x07` in `tests/ownership`): they join strings with `+`, which `char*` does not support.

**A generic type from a module cannot be used inside another one.** `L.List<M.Unique<R>>()` is a syntax error.

**A closure cannot be stored in a struct field,** even a `move(a)` one.

## Not checked

- An uncalled generic function body is never checked, so errors in it stay hidden.

## Not built yet

- `trait`
- Generic bounds: `<T: int | float>`
- Untyped lambdas: `(x) => x + 1`
- `safe` on class methods
- Your own variadic functions (only `extern` ones take `...`)
- Enum values written as expressions: `A = 1 << 2`
- Calling a function before it is declared, without a prototype
