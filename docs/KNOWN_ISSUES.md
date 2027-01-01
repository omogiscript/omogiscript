# Known issues

Problems reproduced on 2026-12-26 with the Linux JIT. Delete an entry when it is fixed.

## Silent wrong behaviour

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

## Errors on code that should work

**Arithmetic with a literal fails when the expected type is optional.** LLVM module verification stops the build. Compute into an `int` variable first (the book, chapter 10, does this).

```
function half(n: int) => int? { return n / 2; }
let x: int? = 8 / 2;
```

**`nullptr` cannot be passed to an `fn(...)` parameter.**

```
function run(g: fn(int) => int) => int { return 1; }
run(nullptr);
```

**A struct in a backtick string prints as an address.** `Console.println(s)` prints its fields.

```
struct S { x: int = 1; }
C.println(`${S()}`);   // prints 0x7ffd...
```

**`a += n` fails when `a` is `i8` and `n` is an `int` variable.** Write `a += n as i8`.

**Three ownership tests do not compile** (`o05`, `o08`, `x07` in `tests/ownership`): they join strings with `+`, which `char*` does not support.

**A closure cannot be stored in a struct field,** even a `move(a)` one.

## Not checked

- An uncalled generic function body is not type-checked. Only calls to unknown functions in it give a warning.

## Generic functions

- Type inference fails when the argument is a generic struct: `function f<U>(a: U*)` with a `B<i64>` argument gives "Callable 'f' not found".
- Explicit type arguments fail with two type parameters: `r<i64, N>(n, 0)` gives "Callable not found"; let the types be inferred.

## Not built yet

- Generic interfaces: no default methods, no inheritance, and one declared in an imported module cannot be used (`can M.Container<i64>` is a syntax error).
- Generic type unions: `<T: int | float>`. Interface bounds (`<T can Shape>`) work on functions, structs and classes; several go as `<T can A + B>`; the body check follows a `T` returned by `this.method()` or a generic function, but not one returned through another object, an array or a smart pointer.
- Untyped lambdas only as direct arguments to plain functions: not with generic, module-qualified or method calls, nor in `let`
- `safe` on class methods
- Your own variadic functions (only `extern` ones take `...`)
- Enum values written as expressions: `A = 1 << 2`
- Calling a function before it is declared, without a prototype
