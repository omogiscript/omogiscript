# OmogiScript Audio Guide

Which audio library to use, what the repo already has, and a plan for extending it.
Based on a read of the repo (`standard/1/Audio.oms`, `standard/1/c/miniaudio.oms`,
`standard/1/c/openal.oms`, the Android overlay, `dependencies/deps.json`,
`THIRD_PARTY.md`, `examples/programs/gb/audio_al.oms`). Nothing here has been built or
run yet. Items marked **verify** are assumptions to check first.

---

## 1. Decision

**Use miniaudio as the primary audio backend. Keep OpenAL only for the existing PCM
streaming path (emulator), and plan to retire it unless you need 3D audio.**

| | miniaudio | OpenAL Soft |
|---|---|---|
| License | Public domain / MIT-0 | LGPL-2.0-or-later |
| Matches project license (MIT-0) | Yes | No: dynamic linking, license texts and source pointers required when you ship |
| Source form | Single C file, no dependencies | Large CMake project; the repo ships a prebuilt Win64 DLL |
| Build story in `deps.json` | Built per target: windows, linux, android | Not in `deps.json`; only a prebuilt Windows DLL is referenced |
| Playback of files (wav/mp3/flac/ogg) | Built-in decoders and `ma_engine` | You must decode yourself and feed buffers |
| Raw PCM streaming | `ma_device` data callback, or a ring buffer | Source + queued buffers (what `audio_al.oms` does) |
| 3D / HRTF / effects | Basic spatialization | Stronger; HRTF is a main selling point |

Use both only if you need OpenAL's HRTF or positional audio, or you don't want to touch
the emulator's streaming code yet. If you keep both, expose them as two separate modules
rather than one abstraction that hides the difference.

---

## 2. What is already in the repo

```
standard/1/Audio.oms                      high-level module (miniaudio): Engine, Sound
standard/1/c/miniaudio.oms                11 extern bindings to miniaudio.dll
standard/1/c/openal.oms                   20 extern bindings to soft_oal.dll (Windows only)
standard/1/platform/android/c/openal.oms  mini-OpenAL implemented on AAudio
examples/programs/gb/audio_al.oms         PcmOut: PCM stream on OpenAL (12 buffers, ring)
examples/graphics/audio/audio.oms         example using Audio.oms
dependencies/miniaudio/                   miniaudio.h, miniaudio_dll.c, Windows DLL/lib
dependencies/openal-soft-1.24.3-bin/      prebuilt OpenAL Soft
```

### Current `Audio.oms` API

```
Engine   init() free() setVolume(v) play(path)          // fire-and-forget
Sound    load(engine, path) free() start() stop()
         setVolume(v) setLooping(on) isPlaying()
```

### Observations

- **OpenAL path is Windows-only on desktop.** The binding points at
  `dependencies/openal-soft-1.24.3-bin/bin/Win64/soft_oal.dll`. The README also says audio
  is still Windows-only on Linux.
- **Android already runs without real OpenAL.** The overlay re-implements the small subset
  `audio_al.oms` needs (one source, queued buffers) on top of AAudio, with the same names
  and signatures. It is documented as not thread safe and callback-free: data moves
  whenever the source is queried, queued or played.
- **miniaudio is already a build target.** `deps.json` builds it for windows, linux and
  android and lists `ma_device_init` and `ma_decoder_init_file` under `mustExport`, but
  `miniaudio.oms` does not bind them yet. That is the obvious next step.
- **Struct sizes are hardcoded.** `Audio.oms` allocates 8192 bytes for `ma_engine` and
  2048 for `ma_sound`. This works until a miniaudio update grows those structs, and the
  failure is memory corruption rather than an error.

---

## 3. Recommended architecture

```
standard/1/Audio.oms         high-level: Engine, Sound         (miniaudio engine)
standard/1/AudioStream.oms   PCM output: push samples         (miniaudio device + ring buffer)
standard/1/Audio3D.oms       optional: positional / HRTF       (OpenAL, only if needed)
```

- `Audio` stays the default for sound effects and music.
- `AudioStream` replaces `PcmOut` for emulators, synths and anything that generates samples.
- `Audio3D` exists only if a real need appears. Don't build it speculatively.

---

## 4. Step-by-step plan

### Step 1: remove the size guesses

Ask miniaudio for the real sizes instead of hardcoding them. Either:

- add a tiny C shim to `miniaudio_dll.c` that exports `om_ma_engine_size()` and
  `om_ma_sound_size()` (returning `sizeof(...)`), or
- have the shim allocate and free the objects (`om_ma_engine_new/free`), so scripts only
  ever hold an opaque pointer.

The second option is safer and also fixes the layout problem on every target.

### Step 2: finish `Audio.oms`

Add what a game or app typically needs:

- `Sound.seek(frame)`, `Sound.lengthFrames()`, `Sound.setPitch()`, `Sound.setPan()`
- `Engine.setListener...` for basic 2D/3D positioning (miniaudio supports this natively)
- Return error codes (`ma_result`) instead of collapsing everything to `bool`
- Load flags: `MA_SOUND_FLAG_STREAM` for music, `MA_SOUND_FLAG_DECODE` for short effects

### Step 3: add `AudioStream` (PCM output)

Two designs; pick by what OmogiScript can do:

1. **Callback design.** Bind `ma_device_init`, give it a data callback that fills the
   output buffer. This is the lowest latency, but needs OmogiScript to pass a function
   pointer into C and be callable from miniaudio's audio thread. **Verify** that the
   compiler supports this and that the callback is safe with the JIT (no allocation, no
   locks held across the call).
2. **Ring-buffer design (no callback from script).** Do the callback in C inside
   `miniaudio_dll.c`: the shim owns the `ma_device` and an `ma_pcm_rb`. The script pushes
   frames with a plain function (`om_stream_write(frames, n)`) and the C callback drains
   it. This matches how `PcmOut` is used today (the emulator pushes chunks every frame),
   avoids calling script code from the audio thread, and works the same on every target.

Design 2 is the safer first version. Keep `PcmOut`'s surface: `open(rate)`,
`openEx(rate, channels, chunk)`, `write(samples, frames)`, `flush()`, `close()`, plus
`queuedFrames()` so callers can pace themselves.

### Step 4: migrate the emulator

- Port `audio_al.oms` to `AudioStream` behind the same method names, so
  `emu.oms`, `ps1_spu.oms` and `n64_ai.oms` change little.
- Compare underrun behaviour and latency against OpenAL before deleting anything.
  `audio_al.oms` contains pre-roll buffers and a free-buffer ring for good reasons; the
  ring buffer in miniaudio should make that code unnecessary, but test it on real games.
- Once it works on Windows and Android, the Android AAudio overlay can go, because
  miniaudio already targets AAudio/OpenSL on Android.

### Step 5: Linux

miniaudio builds for Linux in `deps.json` (links `dl`, `m`, `pthread`) and selects
ALSA/PulseAudio/JACK at runtime. So Linux audio should come almost free once `Audio.oms`
goes through the shim. **Verify** with a headless run: miniaudio has a null backend you
can use in CI.

### Step 6 (optional): decide on OpenAL

Remove it if nothing needs HRTF or true 3D. That drops the LGPL obligation from
`THIRD_PARTY.md` for the audio side (ffmpeg is still LGPL).

---

## 5. Pitfalls

- **Threading.** miniaudio runs its own audio thread. Never touch an `ma_sound` from a
  script thread while another thread frees it. Wrap start/stop/free behind one lock, or
  restrict them to the main thread.
- **Sample format.** Emulators produce `i16`, miniaudio engines run in `f32`. Convert in
  the shim (`ma_pcm_s16_to_f32`) or open the stream device with `ma_format_s16` and let
  miniaudio convert. Don't convert in script per sample.
- **Sample rate.** Ask for the device rate rather than forcing 44100. miniaudio resamples,
  but resampling costs CPU and adds latency, so match the source rate when you can.
- **Latency.** Smaller device periods mean lower latency but more underruns. Expose the
  period size, like `PcmOut`'s `chunk` parameter, instead of hardcoding it.
- **Paths.** `ma_engine_play_sound` takes a `char*` path. On Windows with non-ASCII paths
  you want the wide-char variants (`ma_sound_init_from_file_w`) or UTF-8 conversion.
  **Verify** how the language's strings encode paths.
- **Shipping.** The DLL name is hardcoded in the `extern` block
  (`dependencies/miniaudio/miniaudio.dll`). `deps.json` produces `libminiaudio.so` on
  Linux and Android, so the bindings need per-target `extern` paths or an overlay, the way
  Android already overlays `openal.oms`.
- **Licensing.** If OpenAL stays in a release, keep its license text with the binaries,
  link it dynamically, and point to the source of the exact version, as `THIRD_PARTY.md`
  already says.

---

## 6. Testing

- **Headless smoke test.** Initialise the engine with the null backend, load a short WAV,
  start it, poll `isPlaying()` until it stops, free everything, and check no error codes.
  This runs in CI on all desktop targets.
- **Stream test.** Push a generated sine wave through `AudioStream` for a few seconds and
  count how many frames were consumed (`queuedFrames()` should go down). No speakers
  needed with the null backend.
- **Leak and lifetime test.** Create and free 1000 `Sound` objects in a loop, which catches
  struct-size mistakes early.
- **Manual listening test.** The emulator is a good soak test: run a game for ten minutes
  and listen for clicks (underruns) and drift (producer faster than the device).

---

## 7. Suggested order of work

1. Add the C shim with allocation and size helpers (Step 1).
2. Expand `Audio.oms` and add the headless smoke test (Step 2).
3. Build `AudioStream` on the ring-buffer design (Step 3).
4. Port `audio_al.oms` and compare (Step 4).
5. Wire Linux (Step 5), then decide OpenAL's future (Step 6).

Each step is useful on its own and doesn't break existing programs, because the public
`Audio` and `PcmOut` names stay stable until step 4.
