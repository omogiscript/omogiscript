# Your first 30 minutes

Save each program to a file and run it with `oms file.oms`. To build an executable, use `oms file.oms --make -o app.exe`.

## 1. Hello

```
module Console = import "standard/1/Console.oms";

function main() => int {
    let name: char* = "world";
    Console.println(`hello ${name}`);      // backticks fill in ${...}
    return 0;
}
```

## 2. Values, loops, match

```
module Console = import "standard/1/Console.oms";

function size(n: int) => char* {
    match (n) {
        0 => { return "none"; }
        1...9 => { return "a few"; }         // includes 9
        _ => { return "many"; }               // everything else
    }
    return "";
}

function main() => int {
    let total: int = 0;
    for (i in 0..<5) { total = total + i; }    // 0 1 2 3 4; use 0...5 to include 5
    Console.println(`${total} is ${size(total)}`);
    return 0;
}
```

## 3. A struct and a list

```
module Console = import "standard/1/Console.oms";
module L = import "standard/1/List.oms";

struct Item {
    name: char* = "";
    count: int = 0;
}

function main() => int {
    let items: L.List<Item>;
    defer items.free();                    // runs when main ends

    let apple: Item;
    apple.name = "apple";
    apple.count = 3;
    items.push(apple);

    for (i in 0..<items.len) {
        let it: Item = items.at(i);
        Console.println(`${it.name}: ${it.count}`);
    }
    return 0;
}
```

## 4. Look things up by name

```
module Console = import "standard/1/Console.oms";
module M = import "standard/1/Map.oms";

function main() => int {
    let stock: M.StrMap<int>;
    stock.init();
    defer stock.free();
    stock.put("apple", 3);

    let n: int;
    if (stock.get("apple", &n)) { Console.println(`apples: ${n}`); }
    if (!stock.has("pear")) { Console.println("no pears"); }
    return 0;
}
```

## 5. Read input

```
module Console = import "standard/1/Console.oms";
module Str = import "standard/1/String.oms";

function main() => int {
    let line: Str.String;
    Console.println("Type a number:");
    if (Console.readLine(&line)) {
        line.trim();
        if (line.isInt()) { Console.println(`twice that is ${line.toInt(0) * 2}`); }
        else { Console.println("that is not a number"); }
    }
    return 0;
}
```

## When something goes wrong

- `list.at(i)` out of range stops the program with a message. Use `get(i, &out)` when the index may be wrong.
- Comparing an `int` with a length (`u64`) can surprise you when the `int` is negative. Cast first:
  `if (j < items.len as int)`.
- A function needs `()` to be called: `stderr()`, not `stderr`.

## Testing a newer standard library

`standard/...` imports come from the installed toolchain, even inside a copy of the repository. To use another one, set
`OMOGISCRIPT_ROOT` to the folder that **contains** `standard`:

```
$env:OMOGISCRIPT_ROOT = "C:\path\to\omogiscript"     # PowerShell, this window only
export OMOGISCRIPT_ROOT=/path/to/omogiscript         # Linux shells
```

## Next

[List, Map and String](COLLECTIONS.md), then the [syntax guide](OMOGISCRIPT_SYNTAX_GUIDE.md).
