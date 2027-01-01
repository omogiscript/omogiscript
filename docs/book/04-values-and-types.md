# Values, types and operators

## Variables and constants

```omogiscript
module Console = import "standard/1/Console.oms";

const LIMIT: int = 10;

function main() => int {
    let count: int = 3;       // type written out
    let price = 2.5;          // inferred: double
    let ok: bool = true;
    let letter: char = 'A';
    let name: char* = "Davi";

    count += 4;
    Console.println(`${name} has ${count} of ${LIMIT}`);
    Console.println(count, price, ok, letter);
    return 0;
}
```

```text
Davi has 7 of 10
7 2.5 true A
```

Use `let` for values that change and `const` for values that do not. Backtick strings fill in `${...}`; quoted strings do not.

## Common types

| Type | Meaning |
|---|---|
| `int`, `uint` | 32-bit signed and unsigned |
| `i8`, `i16`, `i64`, `u8`, `u16`, `u64` | Sized integers |
| `float`, `double` | 32-bit and 64-bit floating point |
| `bool`, `char` | Truth value, character |
| `char*` | Text |

## Operators and casts

```omogiscript
module Console = import "standard/1/Console.oms";

function main() => int {
    Console.println(7 / 2);                   // integers divide to an integer
    Console.println(7 % 2);
    Console.println(7 as double / 2.0);       // cast with `as`

    let big: int = 300;
    let small: u8 = big as u8;                // keeps the low 8 bits
    Console.println(small);

    let flags: int = 6;
    Console.println(flags & 2 == 2);          // means (flags & 2) == 2
    return 0;
}
```

```text
3
1
3.5
44
true
```

{% hint style="warning" %}
A value that does not fit its type wraps. The compiler warns but still builds. Bitwise operators bind tighter than comparisons, unlike C.
{% endhint %}

## Try it

Convert 100 degrees Celsius to Fahrenheit using `double`, and print the result.

Next: [control flow](05-control-flow.md).
