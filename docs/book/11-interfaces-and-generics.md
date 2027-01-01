# Interfaces and generics

## Interfaces

An interface is a list of methods. A type promises to have them with `can`. A pointer to the interface, `Shape*`, then accepts any such type.

```omogiscript
module Console = import "standard/1/Console.oms";

interface Shape { area() => int; }

struct Square can Shape {
    side: int = 0;
    area() => int { return this.side * this.side; }
}

struct Rect can Shape {
    w: int = 0;
    h: int = 0;
    area() => int { return this.w * this.h; }
}

function show(s: Shape*) { Console.println(s.area()); }

function main() => int {
    let a = Square { side: 3 };
    let b = Rect { w: 2, h: 5 };
    show(&a);
    show(&b);
    return 0;
}
```

```text
9
10
```

## Generic functions

`<T>` stands for a type, worked out from the arguments.

```omogiscript
module Console = import "standard/1/Console.oms";

function larger<T>(a: T, b: T) => T { return a > b ? a : b; }

function main() => int {
    Console.println(larger(3, 7));
    Console.println(larger(2.5, 1.5));
    return 0;
}
```

```text
7
2.5
```

## Generic structs

```omogiscript
module Console = import "standard/1/Console.oms";

struct Box<T> {
    value: T;
    get() => T { return this.value; }
}

function main() => int {
    let b: Box<int>;
    b.value = 42;
    Console.println(b.get());
    return 0;
}
```

```text
42
```

{% hint style="info" %}
Some generic features are not built yet, such as generic interfaces with default methods and unions like `<T: int | float>`. See [known issues](https://github.com/omogiscript/omogiscript/blob/main/docs/KNOWN_ISSUES.md).
{% endhint %}

## Try it

Add a `Circle` that `can Shape` and pass it to `show`.

Next: [memory and safety](12-memory-and-safety.md).
