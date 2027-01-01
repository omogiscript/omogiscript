# Advanced installation

## Manual install

Download the archive for your system and `SHA256SUMS.txt` from [Releases](https://github.com/omogiscript/omogiscript/releases), check the hash, extract, and add the folder that contains `oms` to your `PATH`. Builds marked "Pre-release" are nightlies.

On Linux you also need these libraries (glibc 2.38 or newer):

```bash
sudo apt-get install -y curl libcurl4t64 libxml2 libglfw3 libgl1 libvulkan1 libshaderc1 libwebp7 gcc g++
```

## Android

```
oms --setup android
oms --target android --run file.oms
```

Only arm64 on a single device has been tried. See [section 2 of the syntax guide](OMOGISCRIPT_SYNTAX_GUIDE.md).

## Channels

```
oms update --check             # only look
oms update --channel stable    # official releases
oms update --channel nightly   # newest changes, may break
oms uninstall --purge          # also remove the build cache, and the Android SDK oms set up
```

Set `OMS_NO_UPDATE_CHECK=1` to turn off the update notice.

## From source

See the [build guide](BUILD.md).
