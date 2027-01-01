# Install and set up

## Linux

x86_64, Ubuntu 24.04 or newer:

```bash
curl -fsSL https://raw.githubusercontent.com/omogiscript/omogiscript/main/tools/installer/install.sh | sh
```

## Windows

x64, in PowerShell:

```powershell
irm https://raw.githubusercontent.com/omogiscript/omogiscript/main/tools/installer/install.ps1 | iex
```

Open a new terminal and check the install:

```
oms --version
```

## In the browser

To try the language without installing, [open the playground in Codespaces](https://codespaces.new/omogiscript/omogiscript-playground). The engine and the VS Code extension are set up for you. When setup finishes, open a new terminal and run `oms hello.oms`. Codespaces uses your GitHub account's usage allowance.

## Editor

In VS Code, install the extension `omogiscript.omogiscript-langserver`.

## Keeping up to date

```
oms update
```

Manual installs and Android are covered in the [advanced installation page](https://github.com/omogiscript/omogiscript/blob/main/docs/guide/INSTALL_ADVANCED.md).

Next: [your first program](03-hello-world.md).
