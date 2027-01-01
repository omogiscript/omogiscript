# Functions and closures

Declare the parameter types and, after `=>`, the return type. Without `=>` a function returns nothing. A parameter can have a default. Declare a function before you call it.

```omogiscript
module Console = import "standard/1/Console.oms";

function add(a: int, b: int) => int { return a + b; }

function greet(name: char*, times: int = 1) {
    for (i in 0..<times) { Console.println(`hi ${name}`); }
}

function apply(f: fn(int, int) => int, x: int, y: int) => int { return f(x, y); }

function main() => int {
    Console.println(add(2, 3));
    greet("Ada");
    greet("Linus", 2);
    Console.println(apply(add, 10, 20));    // functions are values
    return 0;
}
```

```text
5
hi Ada
hi Linus
hi Linus
30
```

## Closures

A function inside another one can use its variables. Pass or store it with the type `closure(...)`.

```omogiscript
module Console = import "standard/1/Console.oms";

function main() => int {
    let bonus: int = 100;
    let addBonus: closure(int) => int = (x: int) => x + bonus;
    Console.println(addBonus(5));
    bonus = 200;
    Console.println(addBonus(5));           // sees the new value
    return 0;
}
```

```text
105
205
```

Such a closure cannot be returned from the function that made it, because it refers to that function's variables.

## Try it

Write `isEven(n: int) => bool` and use it to print the even numbers up to 20.

Next: [strings](07-strings.md).
