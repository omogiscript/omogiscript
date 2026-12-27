# Builds stb (images, fonts) and lunasvg (SVG) as static arm64 libraries for --target android,
# then points the Android library files at them. Run from the repo root:
#   powershell -ExecutionPolicy Bypass -File tools\android\build-images.ps1 -Ndk <ndk folder>
param([string]$Ndk = $env:ANDROID_NDK_HOME, [string]$Std = "bin\Release-windows-x86_64\standard")
$ErrorActionPreference = "Stop"
if (-not $Ndk) { throw "Pass -Ndk <ndk folder> or set ANDROID_NDK_HOME." }
$bin = "$Ndk\toolchains\llvm\prebuilt\windows-x86_64\bin"
$cc = "$bin\aarch64-linux-android29-clang.cmd"
$cxx = "$bin\aarch64-linux-android29-clang++.cmd"
$ar = "$bin\llvm-ar.exe"
function Check { if ($LASTEXITCODE -ne 0) { throw "Build step failed." } }

$stb = "dependencies\stb\bin\android"
$svg = "dependencies\lunasvg\bin\android"
New-Item -ItemType Directory -Force $stb, $svg, "$svg\obj" | Out-Null

& $cc -O2 -fPIC -Idependencies\stb\include -c dependencies\stb\src\stb_impl.c -o "$stb\stb.o"; Check
& $ar rcs "$stb\libomstb.a" "$stb\stb.o"; Check

$L = "dependencies\lunasvg\src\lunasvg"
if (-not (Test-Path "$L\include\lunasvg.h")) {
    git init -q $L
    git -C $L fetch -q --depth 1 https://github.com/sammycage/lunasvg.git 470e78e2953dcf0d4b46322d64eed6ca84156fec; Check
    git -C $L checkout -q FETCH_HEAD; Check
}
$defs = "-DLUNASVG_BUILD_STATIC", "-DPLUTOVG_BUILD_STATIC", "-O2", "-fPIC",
        "-I$L\include", "-I$L\source", "-I$L\plutovg\include", "-I$L\plutovg\source"
Remove-Item "$svg\obj\*.o" -ErrorAction SilentlyContinue
foreach ($f in Get-ChildItem "$L\plutovg\source\*.c") { & $cc @defs -c $f.FullName -o "$svg\obj\pv_$($f.BaseName).o"; Check }
foreach ($f in @(Get-ChildItem "$L\source\*.cpp") + @(Get-Item "dependencies\lunasvg\src\svg_impl.cpp")) {
    & $cxx -std=c++17 @defs -c $f.FullName -o "$svg\obj\$($f.BaseName).o"; Check
}
& $ar rcs "$svg\obj\libsvg.a" (Get-ChildItem "$svg\obj\*.o").FullName; Check

# lunasvg is C++: fold the C++ runtime into the same archive (the app is linked as C)
$sys = "$Ndk\toolchains\llvm\prebuilt\windows-x86_64\sysroot\usr\lib\aarch64-linux-android"
$out = "$svg\libomsvg.a"
Remove-Item $out -ErrorAction SilentlyContinue
$mri = "create $out`naddlib $svg\obj\libsvg.a`naddlib $sys\libc++_static.a`naddlib $sys\libc++abi.a`nsave`nend" -replace "\\", "/"
$mri | & $ar -M; Check

# Android library files = the desktop bindings, pointed at the static libraries
foreach ($pair in @(@("image", "$stb\libomstb.a"), @("font", "$stb\libomstb.a"), @("svg", $out))) {
    $name = $pair[0]; $lib = $pair[1] -replace "\\", "/"
    $text = Get-Content "standard\1\c\$name.oms" -Raw
    $text = $text -replace '(?m)^extern [^{]*\{', "extern `"$lib`" {"
    foreach ($root in @("standard", $Std)) {
        $dst = "$root\1\platform\android\c\$name.oms"
        if (Test-Path "$root\1\platform\android\c") { [IO.File]::WriteAllText("$PWD\$dst", $text) }
    }
}
Write-Host "Done. Now run: oms --target android --run examples\programs\gb\emu.oms"
