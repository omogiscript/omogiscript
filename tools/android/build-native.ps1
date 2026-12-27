# Builds HarfBuzz (shaped text) and shaderc (shader compiling) for --target android (arm64).
#   powershell -ExecutionPolicy Bypass -File tools\android\build-native.ps1 -Ndk <ndk folder>
# libharfbuzz.so goes into the APK, which needs an oms rebuilt with the extra-libraries change.
param([string]$Ndk = $env:ANDROID_NDK_HOME, [string]$Std = "bin\Release-windows-x86_64\standard", [string]$HbVersion = "15.2.0")
$ErrorActionPreference = "Stop"
if (-not $Ndk) { throw "Pass -Ndk <ndk folder> or set ANDROID_NDK_HOME." }
$tc = "$Ndk\toolchains\llvm\prebuilt\windows-x86_64"
function Check { if ($LASTEXITCODE -ne 0) { throw "Build step failed." } }

# HarfBuzz
$work = "dist\harfbuzz-android"
$so = "dependencies\android\arm64-v8a"
New-Item -ItemType Directory -Force $work, $so | Out-Null
$tar = "$work\harfbuzz-$HbVersion.tar.xz"
if (-not (Test-Path $tar)) {
    Invoke-WebRequest "https://github.com/harfbuzz/harfbuzz/releases/download/$HbVersion/harfbuzz-$HbVersion.tar.xz" -OutFile $tar -UseBasicParsing
}
tar.exe -xf $tar -C $work "harfbuzz-$HbVersion/src"; Check
& "$tc\bin\aarch64-linux-android29-clang++.cmd" -std=c++17 -O2 -shared -fPIC -fno-exceptions -fno-rtti -static-libstdc++ `
    "-Wl,-soname,libharfbuzz.so" "-Wl,-z,max-page-size=16384" "$work\harfbuzz-$HbVersion\src\harfbuzz.cc" -o "$so\libharfbuzz.so"; Check

# shaderc, from the sources inside the NDK
$mk = "$Ndk\sources\third_party\shaderc\Android.mk"
if (-not (Test-Path $mk)) { Write-Warning "This NDK has no shaderc sources; HarfBuzz is built, shaderc is skipped."; return }
$out = "dependencies\shaderc\bin\android"
New-Item -ItemType Directory -Force $out | Out-Null
# Not libshaderc_combined: its merge step fails on Windows, so build the parts and merge them below.
$libs = "glslang", "OGLCompiler", "OSDependent", "shaderc", "shaderc_util", "SPIRV", "HLSL", "SPIRV-Tools", "SPIRV-Tools-opt"
& "$Ndk\ndk-build.cmd" "NDK_PROJECT_PATH=$out" "APP_BUILD_SCRIPT=$mk" APP_ABI=arm64-v8a APP_PLATFORM=android-29 APP_STL=c++_static $libs -j8; Check
$sys = "$tc\sysroot\usr\lib\aarch64-linux-android"
$lib = "$out\libomshaderc.a"
Remove-Item $lib -ErrorAction SilentlyContinue
$parts = @($libs | ForEach-Object { "$out\obj\local\arm64-v8a\lib$_.a" }) + "$sys\libc++_static.a", "$sys\libc++abi.a"
$mri = (@("create $lib") + ($parts | ForEach-Object { "addlib $_" }) + "save", "end") -join "`n" -replace "\\", "/"
$mri | & "$tc\bin\llvm-ar.exe" -M; Check

$text = Get-Content "standard\1\c\shaderc.oms" -Raw
$text = $text -replace '(?m)^extern [^{]*\{', "extern `"$($lib -replace '\\', '/')`" {"
foreach ($root in @("standard", $Std)) {
    if (Test-Path "$root\1\platform\android\c") { [IO.File]::WriteAllText("$PWD\$root\1\platform\android\c\shaderc.oms", $text) }
}
Write-Host "Done."