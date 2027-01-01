# Strings

There are two kinds of text. `char*` is fixed text, such as a literal. `Str.String` is text you can change.

## Templates

Backticks fill in `${...}`.

```omogiscript
module Console = import "standard/1/Console.oms";

function main() => int {
    let name: char* = "Ada";
    let age: int = 36;
    Console.println(`${name} is ${age}, next year ${age + 1}`);
    return 0;
}
```

```text
Ada is 36, next year 37
```

## Str.String

```omogiscript
module Console = import "standard/1/Console.oms";
module Str = import "standard/1/String.oms";

function main() => int {
    let s: Str.String;
    defer s.free();                 // release its memory when main ends

    s.set("  Hello  ");
    s.trim();
    s.append(", world");
    Console.println(s.cstr());
    Console.println(s.len);
    Console.println(s.indexOf("world"));
    Console.println(s.startsWith("Hell"));
    return 0;
}
```

```text
Hello, world
12
7
true
```

`cstr()` gives the `char*` form. `defer` runs a statement when the surrounding block ends. Do not copy a `Str.String` with `=`.

{% hint style="warning" %}
`+` on two `char*` values does not join them. Use a template.
{% endhint %}

## Try it

Make a `Str.String`, turn it to upper case with `toUpper()` and print it.

Next: [arrays, lists and maps](08-collections.md).
