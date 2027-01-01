# Arrays, lists and maps

## Arrays

An array has a fixed size.

```omogiscript
module Console = import "standard/1/Console.oms";

function main() => int {
    let scores: int[3];
    scores[0] = 70;
    scores[1] = 85;
    Console.println(scores);
    return 0;
}
```

```text
[70, 85, 0]
```

{% hint style="warning" %}
Array indexes are not checked by default. Run with `oms --checks=all file.oms` while learning.
{% endhint %}

## Lists

A list grows as you add to it. `at(i)` stops the program if `i` is out of range; `get(i, &out)` returns `false` instead. `&out` passes the address of `out`, so the method can fill it in.

```omogiscript
module Console = import "standard/1/Console.oms";
module L = import "standard/1/List.oms";

function main() => int {
    let xs: L.List<int>;
    defer xs.free();

    xs.push(10);
    xs.push(30);
    xs.insert(1, 20);
    Console.println(xs);
    Console.println(xs.len);

    let out: int;
    if (!xs.get(9, &out)) { Console.println("no item 9"); }
    return 0;
}
```

```text
[10, 20, 30]
3
no item 9
```

## Maps

Use `StrMap` to look things up by name. Call `init()` first.

```omogiscript
module Console = import "standard/1/Console.oms";
module M = import "standard/1/Map.oms";

function main() => int {
    let ages: M.StrMap<int>;
    ages.init();
    defer ages.free();

    ages.put("ada", 36);
    ages.put("ada", 37);            // replaces

    let age: int;
    if (ages.get("ada", &age)) { Console.println(age); }
    Console.println(ages.has("bob"));
    return 0;
}
```

```text
37
false
```

## Try it

Push five numbers into a list and print their sum.

Next: [structs, classes and enums](09-structs-classes-enums.md).
