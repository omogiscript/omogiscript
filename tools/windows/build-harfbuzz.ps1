# Builds dependencies\harfbuzz\bin\harfbuzz.dll with the bundled llvm-mingw and adds it to the deps release.
#   .\tools\windows\build-harfbuzz.ps1            build only
#   .\tools\windows\build-harfbuzz.ps1 -Upload    build, zip, update SHA256SUMS.txt and upload
param(
    [string]$Version = "15.2.0",
    [string]$Tag = "deps-v2",
    [switch]$Upload
)
$ErrorActionPreference = "Stop"
$ProgressPreference = "SilentlyContinue"
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12

$root  = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
$clang = Join-Path $root "dependencies\toolchain\llvm-mingw\bin\clang++.exe"
if (-not (Test-Path $clang)) { throw "Missing $clang (run tools\windows\get-deps.ps1 first)" }

$work = Join-Path $root "dist\harfbuzz-build"
$dest = Join-Path $root "dependencies\harfbuzz"
New-Item -ItemType Directory -Force $work, "$dest\bin" | Out-Null

$archive = Join-Path $work "harfbuzz-$Version.tar.xz"
if (-not (Test-Path $archive)) {
    Invoke-WebRequest "https://github.com/harfbuzz/harfbuzz/releases/download/$Version/harfbuzz-$Version.tar.xz" -OutFile $archive -UseBasicParsing
}
# only what the build needs: other files in the archive (links such as CLAUDE.md) fail to extract on Windows
tar.exe -xf $archive -C $work "harfbuzz-$Version/src" "harfbuzz-$Version/COPYING"
if ($LASTEXITCODE -ne 0) { throw "Extract failed" }
$src = Join-Path $work "harfbuzz-$Version"

Write-Host "Compiling HarfBuzz $Version (takes a minute or so) ..."
& $clang -std=c++17 -O2 -shared -static -fno-exceptions -fno-rtti -s "-Wl,--export-all-symbols" `
    -o "$dest\bin\harfbuzz.dll" "$src\src\harfbuzz.cc"
if ($LASTEXITCODE -ne 0) { throw "Build failed" }
Copy-Item "$src\COPYING" "$dest\COPYING" -Force
Write-Host "Built $dest\bin\harfbuzz.dll"

if (-not $Upload) { return }

$out = Join-Path $root "dist\$Tag-upload"
New-Item -ItemType Directory -Force $out | Out-Null
$file = "harfbuzz-windows-x64.zip"
tar.exe -a -cf "$out\$file" -C "$root\dependencies" harfbuzz
if ($LASTEXITCODE -ne 0) { throw "Zip failed" }

# keep the other entries: start from the checksum list that is on the release now
gh release download $Tag --pattern SHA256SUMS.txt --dir $out --clobber
if ($LASTEXITCODE -ne 0) { throw "Could not download SHA256SUMS.txt" }
$sums = @(Get-Content "$out\SHA256SUMS.txt" | Where-Object { $_ -and $_ -notmatch [regex]::Escape($file) })
$sums += "$((Get-FileHash "$out\$file" -Algorithm SHA256).Hash)  $file"
$sums | Set-Content "$out\SHA256SUMS.txt" -Encoding ascii

gh release upload $Tag "$out\$file" "$out\SHA256SUMS.txt" --clobber
if ($LASTEXITCODE -ne 0) { throw "Upload failed" }
Write-Host "Uploaded $file to $Tag"
