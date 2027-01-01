# Modules and packages

## Your own modules

Put this in `shapes.oms`:

```omogiscript
function square(n: int) => int { return n * n; }
```

and this next to it in `main.oms`:

```omogiscript
module Console = import "standard/1/Console.oms";
module Shapes = import "shapes.oms";

function main() => int {
    Console.println(Shapes.square(4));
    return 0;
}
```

```
oms main.oms
```

```text
16
```

## Packages

A package is a repository with a `src/mod.oms` file. GitHub tags are its versions.

Start a library and an app in two folders side by side:

```
mkdir greet
cd greet
oms pkg init greet --lib
cd ..
mkdir app
cd app
oms pkg init app
cd ..
```

Put this in `greet/src/mod.oms`:

```omogiscript
function answer() => int { return 42; }
```

and this in `app/src/main.oms`:

```omogiscript
module Console = import "standard/1/Console.oms";
module Greet = import "greet";

function main() => int {
    Console.println(Greet.answer());
    return 0;
}
```

Then, inside `app`:

```
oms pkg add greet --path ../greet
oms pkg install
oms src/main.oms
```

```text
42
```

## Sharing

From the library folder, `oms pkg publish 0.1.0` tags and pushes it to GitHub. Others add it with:

```
oms i github:you/greet
```

The [package guide](https://github.com/omogiscript/omogiscript/blob/main/docs/guide/PACKAGES.md) covers version ranges and private repositories.

## Try it

Add a second function to `greet` and call it from the app.

Next chapter: a command-line tool (not written yet).
