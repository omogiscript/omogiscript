<!-- OMOGISCRIPT_INTERFACES_AND_CAN_AS_GUIDE.md -->
# Interfaces and `can as`: a beginner's guide

> **Status (2026-12-27): built and tested.** `can as`, interfaces, default method bodies and generic bounds all work. The exact rules are in `OMOGISCRIPT_SYNTAX_GUIDE.md` §7.

You need the basics first: functions, `let`, structs and classes (syntax guide §5 to §7). Nothing else.

---

## 1. The one idea: `can`

In OmogiScript, `can` means **"this type is able to do this."**

You may already know one use of it, operator overloading, which is built and works today:

```omogiscript
Num can * (o: Num*) => int { ... }     // a Num can be multiplied
```

That line teaches the compiler a new ability: after it, `a * b` works for `Num`.

This guide covers two more abilities:

| New thing | What it says | One-line example |
|---|---|---|
| `can as` | "this type can be turned into another type" | `Str.String can as i64 { ... }` |
| `interface` | "here is a list of abilities a type promises to have" | `interface Shape { area() => f64; }` |

---

## 2. `can as`: teaching a type to convert

### The problem

```omogiscript
let a = Console.input("first number? ");   // a is text (a Str.String), not a number
let b = Console.input("second number? ");
add(a, b);                                  // add wants numbers, so the compiler refuses
```

`Console.input` returns text. The compiler has no idea how to turn text into a number, so it stops. Nothing in `Console.oms` or the String type does that conversion for you today.

### The fix

You write the conversion once, next to the type, using `can as`:

```omogiscript
struct Meters { v: i64; }

Meters can as i64 { return this.v; }
```

Read it out loud: *"Meters can be used as an i64, and here is how."* A conversion takes no parameters (the value is `this`), and it must return the type named after `as`. The same works for library types such as `Str.String`.

### Using it

```omogiscript
let n = m as i64;      // you wrote `as`, so anyone reading the code can see a conversion happens
```

### Letting the compiler pick it

Mark the conversion `implicit`, and the compiler may use it by itself:

```omogiscript
Meters can implicit as i64 { return this.v; }
```

It only does this for **call arguments**, not for `let`, assignments, `return` or operators. A plain `can as` is never used on its own.

### Rules of thumb

- **While you are learning, write `as` yourself.** It shows you where conversions happen.
- **A conversion should do one obvious thing.**
- **Think about failure.** There is no built-in way for a conversion to fail, so your code decides what it returns for bad input.

---

## 3. Interfaces: a promise a type makes

### The problem

You have two kinds of shape, and both can tell you their area:

```omogiscript
class Circle { ... area() => f64 { ... } }
class Rect   { ... area() => f64 { ... } }
```

You want ONE function that prints the area of either. Without a shared promise you would write `printCircleArea` and `printRectArea`.

### An interface is a promise

```omogiscript
interface Shape {
    area() => f64;
}
```

This says: *"Anything that is a Shape has an `area()` method that returns an `f64`."* An interface has no data, only the list of promises (a method may also have a default body, shown below).

### Keeping the promise

A class says it keeps the promise with `can`, then writes the method:

```omogiscript
class Circle can Shape {
    r: f64 = 1.0;
    public area() => f64 { return 3.14159 * this.r * this.r; }
}

class Rect can Shape {
    w: f64 = 1.0;
    h: f64 = 1.0;
    public area() => f64 { return this.w * this.h; }
}
```

### Using it

```omogiscript
function show(s: Shape*) => void {
    Console.println(s.area());        // works for Circle, Rect, or anything else that can Shape
}
```

`show` does not know or care which kind of shape it gets. It only knows the promise.

### Interface or parent class?

A class can have **one** parent (`class D : B`). A class should be able to keep **many** promises. That is the main reason interfaces exist: they let one type be "a Shape and Printable and Comparable" without needing several parents.

### What the compiler checks

If you write `class Circle can Shape` and forget `area`, you get an error that names the missing method. The method's name, parameter types and return type must all match.

### Default methods

```omogiscript
interface Shape {
    area() => f64;
    twice() => f64 { return this.area() * 2.0; }
}
```

A struct, or a class with no parent, that says `can Shape` (on its declaration, or later in the same file) gets `twice()` for free. If it writes its own `twice()`, that one is used. Declare the interface before the type.

### One interface can extend another

`interface Solid : Shape { volume() => f64; }` includes everything in `Shape`.

### Generic bounds

```omogiscript
function total<T can Shape>(a: T*, b: T*) => f64 { return a.area() + b.area(); }
```

`T can Shape` means only types that declare `can Shape` may be used as `T`, and the function may only use `Shape`'s methods on a `T`. Structs and classes take bounds too (`struct Box<T can Shape>`), and several are written `T can A + B`.

### Generic interfaces

```omogiscript
interface Container<T> { get() => T; }
struct Num can Container<i64> { x: i64; get() => i64 { return this.x; } }
struct Box<T> can Container<T> { v: T; get() => T { return this.v; } }
function show(c: Container<i64>*) => void { C.println(`${c.get()}`); }
```

`Container<i64>` and `Container<bool>` are two different promises. Declare the interface before you use it, in the same file. A generic interface cannot yet have default methods or extend another interface.

---

## 4. Which one do I want?

| I want to... | Use | Built today? |
|---|---|---|
| make `a + b` work on my own type | `can +` | yes |
| turn one type into another, like text into a number | `can as` | yes |
| write one function that works with many types that share behavior | `interface` | yes |
| give a class a parent and inherit its code | `class D : B` | yes |

---

## 5. How the pieces fit

All of these are the same family: **`can` followed by an ability.**

```
Num   can *            (o: Num*) => int { ... }    // built
Str.String can as i64                    { ... }    // built
Circle can Shape                                    // built
```

If you remember one thing: **`can` introduces something a type is able to do.**

---

## 6. Not built yet

- Default methods, inheritance and imports for generic interfaces.
- Static interface members.
- Turning a child interface pointer (`Solid*`) into its parent (`Shape*`).
- Defaults for classes that have a parent, or for `T can I;` written in a different file from the type.

---

## 7. Words used here

- **Conversion**: turning a value of one type into another type.
- **Explicit conversion**: you write `as` yourself.
- **Implicit conversion**: the compiler inserts it for you.
- **Hook**: the `can as` function you write that the compiler calls to do a conversion.
- **Interface**: a named list of methods a type promises to have.
- **Keeping the promise** (or *implementing* the interface): writing every method the interface lists.
