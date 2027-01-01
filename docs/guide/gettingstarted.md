# Getting started with OmogiScript

## 1. Install

Linux (x86_64, Ubuntu 24.04 or newer):

```bash
curl -fsSL https://raw.githubusercontent.com/omogiscript/omogiscript/main/tools/installer/install.sh | sh
```

Windows (x64, PowerShell):

```powershell
irm https://raw.githubusercontent.com/omogiscript/omogiscript/main/tools/installer/install.ps1 | iex
```

Open a new terminal.

## 2. Write a program

Save this as `hello.oms`:

```omogiscript
module Console = import "standard/1/Console.oms";

function main() => int {
    Console.println("Hello, OmogiScript");
    return 0;
}
```

## 3. Run it

```
oms hello.oms
```

## Next

* [Learn the language step by step](../book/README.md)
* [Syntax guide](OMOGISCRIPT_SYNTAX_GUIDE.md), the whole language on one page
* [Other ways to install](INSTALL.md)
* [Build the compiler from source](BUILD.md)
