# Control flow

## if and while

```omogiscript
module Console = import "standard/1/Console.oms";

function main() => int {
    let n: int = 3;
    while (n > 0) {
        if (n == 1) { Console.println("last one"); }
        else { Console.println(`${n} to go`); }
        n--;
    }
    return 0;
}
```

```text
3 to go
2 to go
last one
```

## for over a range

`0..<5` stops before 5. `0...5` includes 5.

```omogiscript
module Console = import "standard/1/Console.oms";

function main() => int {
    let total: int = 0;
    for (i in 0..<5) { total += i; }
    Console.println(total);

    for (i in 1...10) {
        if (i % 2 == 0) { continue; }
        if (i > 7) { break; }
        Console.println(i);
    }
    return 0;
}
```

```text
10
1
3
5
7
```

The C form also works: `for (let i: int = 0; i < 5; i = i + 1) { }`.

## match

`match` picks an arm by value. `_` catches everything else. It can also produce a value.

```omogiscript
module Console = import "standard/1/Console.oms";

function main() => int {
    for (n in 0...3) {
        match (n) {
            0 => Console.println("none")
            1, 2 => Console.println("a few")
            _ => Console.println("many")
        }
    }

    let code: int = 2;
    let price = match (code) { 1 => 10, 2 => 20, _ => 0 };
    Console.println(price);
    return 0;
}
```

```text
none
a few
a few
many
20
```

`switch` and `case` are available too. Unlike C, a case never falls through into the next one.

## Try it

Print the numbers 1 to 30, replacing multiples of 3 with `Fizz`, multiples of 5 with `Buzz` and multiples of both with `FizzBuzz`.

Next chapter: functions and closures (not written yet).
