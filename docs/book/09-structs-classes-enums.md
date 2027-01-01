# Structs, classes and enums

## Structs

A struct groups values and can have methods. Every field needs a type or a starting value.

```omogiscript
module Console = import "standard/1/Console.oms";

struct Point {
    x: int = 0;
    y: int = 0;
    sum() => int { return this.x + this.y; }
}

function main() => int {
    let p = Point { x: 3, y: 4 };
    Console.println(p);
    Console.println(p.sum());
    return 0;
}
```

```text
Point { x: 3, y: 4 }
7
```

## Classes

Classes add inheritance and access control. Members are private unless marked `public`. A `virtual` method can be replaced by a subclass with `override`.

```omogiscript
module Console = import "standard/1/Console.oms";

class Animal {
    public name: char* = "";
    public constructor(n: char*) { this.name = n; }
    public virtual sound() => char* { return "..."; }
    public speak() { Console.println(`${this.name} says ${this.sound()}`); }
}

class Dog : Animal {
    public constructor(n: char*) : Animal(n) { }
    public override sound() => char* { return "woof"; }
}

function main() => int {
    let d = Dog("Rex");
    d.speak();
    return 0;
}
```

```text
Rex says woof
```

## Enums

```omogiscript
module Console = import "standard/1/Console.oms";

enum Color { Red, Green, Blue }

function main() => int {
    let c: Color = Color.Green;
    switch (c) {
        case Color.Red: Console.println("stop");
        case Color.Green: Console.println("go");
        default: Console.println("other");
    }
    Console.println(c as int);
    return 0;
}
```

```text
go
1
```

## Try it

Add a `Cat` class that says `meow`.

Next: [optionals and errors](10-optionals-and-errors.md).
