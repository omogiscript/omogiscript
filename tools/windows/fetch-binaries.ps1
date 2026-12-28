# Downloads the Windows DLLs that are neither in git nor built from source here
# (.gitignore's bin/ rule keeps them out). Used by get-deps.ps1 and the Build workflow.
#   .\tools\windows\fetch-binaries.ps1
$ErrorActionPreference = "Stop"
$ProgressPreference = "SilentlyContinue"
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12

$deps = Join-Path (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path "dependencies"
$tmp  = Join-Path ([IO.Path]::GetTempPath()) ([guid]::NewGuid())
New-Item -ItemType Directory $tmp | Out-Null

function Get-Zip($url, $sha256) {
    $zip = Join-Path $tmp ([IO.Path]::GetFileName($url))
    Write-Host "Downloading $url"
    Invoke-WebRequest $url -OutFile $zip -UseBasicParsing
    if ((Get-FileHash $zip -Algorithm SHA256).Hash -ne $sha256) { throw "Checksum mismatch: $url" }
    $dir = "$zip.x"
    Expand-Archive $zip $dir
    return $dir
}

function Copy-Into($from, $to) {
    New-Item -ItemType Directory -Force $to | Out-Null
    Copy-Item $from $to -Force
}

try {
    $dest = Join-Path $deps "glfw\glfw-3.4\bin\lib-mingw-w64"
    if (-not (Test-Path "$dest\glfw3.dll")) {
        $x = Get-Zip "https://github.com/glfw/glfw/releases/download/3.4/glfw-3.4.bin.WIN64.zip" "54efa829400f2a0537f742b2b3bdd74e437bb4f2f048e4b7d3c5557d11a611e6"
        Copy-Into "$x\glfw-3.4.bin.WIN64\lib-mingw-w64\*" $dest
    }

    $dest = Join-Path $deps "openal-soft-1.24.3-bin\bin\Win64"
    if (-not (Test-Path "$dest\soft_oal.dll")) {
        $x = Get-Zip "https://github.com/kcat/openal-soft/releases/download/1.24.3/openal-soft-1.24.3-bin.zip" "03c8c0c0bcdba9d3fb54b0d3c2f9a565f81b3e2a19a538dd394f9b8cb6caaa22"
        Copy-Into "$x\openal-soft-1.24.3-bin\bin\Win64\soft_oal.dll" $dest
    }

    # get-deps.ps1 skips harfbuzz because its folder already exists in git (COPYING)
    $dest = Join-Path $deps "harfbuzz\bin"
    if (-not (Test-Path "$dest\harfbuzz.dll")) {
        $base = "https://github.com/omogiscript/omogiscript/releases/download/deps-v2"
        $sums = Join-Path $tmp "SHA256SUMS.txt"
        Invoke-WebRequest "$base/SHA256SUMS.txt" -OutFile $sums -UseBasicParsing
        $hash = ((Get-Content $sums | Where-Object { $_ -match "harfbuzz-windows-x64\.zip" }) -split "\s+")[0]
        $x = Get-Zip "$base/harfbuzz-windows-x64.zip" $hash
        Copy-Into "$x\harfbuzz\bin\harfbuzz.dll" $dest
    }
} finally {
    Remove-Item $tmp -Recurse -Force -ErrorAction SilentlyContinue
}
