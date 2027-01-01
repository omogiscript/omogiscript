# Install OmogiScript

## Windows

1. Open **PowerShell** from the Start menu.
2. Paste this and press Enter:

```powershell
irm https://raw.githubusercontent.com/omogiscript/omogiscript/main/tools/installer/install.ps1 | iex
```

3. Close PowerShell and open it again.

## Linux

Needs Ubuntu 24.04 or newer, on a 64-bit Intel or AMD computer.

1. Open a terminal.
2. Paste this and press Enter:

```bash
curl -fsSL https://raw.githubusercontent.com/omogiscript/omogiscript/main/tools/installer/install.sh | sh
```

3. Close the terminal and open it again.

## Check that it worked

```
oms --version
```

Next: [write your first program](gettingstarted.md).

Android, manual installs and removing OmogiScript are in [advanced installation](INSTALL_ADVANCED.md).
