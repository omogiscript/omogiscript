# Optionals and error handling

## Optionals

`int?` holds an `int` or nothing (`null`). `??` supplies a fallback.

```omogiscript
module Console = import "standard/1/Console.oms";

function half(n: int) => int? {
    if (n % 2 != 0) { return null; }
    let h: int = n / 2;
    return h;
}

function main() => int {
    Console.println(half(10) ?? -1);
    Console.println(half(7) ?? -1);

    let r = half(8);
    if (r != null) { Console.println(r.value); }
    return 0;
}
```

```text
5
-1
4
```

## Errors

`throw` stops what is running and jumps to the nearest matching `catch`. `finally` runs either way.

```omogiscript
module Console = import "standard/1/Console.oms";

function check(age: int) {
    if (age < 0) { throw "age cannot be negative"; }
    Console.println("ok");
}

function main() => int {
    try {
        check(20);
        check(-1);
    } catch (e: char*) {
        Console.println(e);
    } finally {
        Console.println("done");
    }
    return 0;
}
```

```text
ok
age cannot be negative
done
```

Use an optional when having no value is normal, and `throw` when something went wrong.

## Try it

Write `divide(a: int, b: int) => int?` that returns `null` when `b` is 0.

Next chapter: interfaces and generics (not written yet).
