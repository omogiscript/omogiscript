# Emulator

Run: `oms examples/programs/gb/emu.oms`

| Folder | Holds |
|---|---|
| `emu.oms` | Entry point |
| `app/library` | Game list, scanning, zips, loading, thumbnails |
| `app/ui` | Screens, on-screen controls, file browser, profiles, palettes |
| `app/input` | Key bindings and pad mapping |
| `app/session` | Emulation thread, save states, audio debug |
| `app/storage` | Data folder, settings, ROM and save I/O |
| `app/platform` | OpenAL audio |
| `cores/<name>` | One emulator each. `frontend.oms` connects it to the app |
| `cores/registry.oms` | Which core opens which file |
| `tools` | Stand-alone test runners |
| `docs` | Debug notes (they may still use old paths) |
