# Memory and safety

There is no garbage collector. Ordinary variables are cleaned up for you when their block ends. What you create with `new` you must `delete`.

## new, delete and defer

`defer` runs a statement when the block ends, so put the cleanup next to the creation.

```omogiscript
module Console = import "standard/1/Console.oms";

struct Res {
    name: char*;
    constructor(n: char*) { this.name = n; }
    ~destructor() { Console.println(`closing ${this.name}`); }
}

function main() => int {
    let p: Res* = new Res("heap");
    let a = Res("stack");
    defer delete p;
    Console.println("working");
    return 0;
}
```

```text
working
closing heap
closing stack
```

## Arenas

An arena frees everything made in it at once.

```omogiscript
module Console = import "standard/1/Console.oms";

struct Res {
    id: int = 0;
    ~destructor() { Console.println(`free ${this.id}`); }
}

function main() => int {
    arena a {
        let x: Res* = new(a) Res(1);
        let y: Res* = new(a) Res(2);
        Console.println(x.id + y.id);
    }
    Console.println("after");
    return 0;
}
```

```text
3
free 2
free 1
after
```

Do not keep a pointer into an arena after its block ends. The compiler does not stop you.

## Checks

By default, an array index or a null pointer is not checked. Inside a `safe` block some mistakes stop the program, and inside `try` you can catch them.

```omogiscript
module Console = import "standard/1/Console.oms";

function main() => int {
    let scores: int[3];
    let i: int = 5;
    try {
        safe { scores[i] = 1; }
    } catch (e: char*) {
        Console.println("caught a bad index");
    }
    return 0;
}
```

```text
caught a bad index
```

{% hint style="warning" %}
`safe` is only partly built. It checks some bug classes and is not a memory-safety guarantee.
{% endhint %}

While developing, these help too:

```
oms --checks=all file.oms      # divide, bounds and null checks everywhere
oms --safety-check file.oms    # warnings about likely mistakes
```

## Try it

Add a second `defer` to the first example and see which runs first.

Next: [modules and packages](13-modules-and-packages.md).
