# Developers: downloads the dependencies that are not in git into dependencies\.
#   .\tools\windows\get-deps.ps1
#   .\tools\windows\get-deps.ps1 -Force    (download again and replace)
param(
    [string]$Tag = "deps-v2",
    [string]$Repo = "omogiscript/omogiscript",
    [switch]$Force
)
$ErrorActionPreference = "Stop"
$ProgressPreference = "SilentlyContinue"   # makes downloads much faster on PowerShell 5.1
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12

$root  = Resolve-Path (Join-Path $PSScriptRoot "..\..")
$deps  = Join-Path $root "dependencies"
$cache = Join-Path $root "dist\$Tag"
New-Item -ItemType Directory -Force $cache | Out-Null
$base = "https://github.com/$Repo/releases/download/$Tag"

$sumFile = Join-Path $cache "SHA256SUMS.txt"
Invoke-WebRequest "$base/SHA256SUMS.txt" -OutFile $sumFile -UseBasicParsing

foreach ($line in Get-Content $sumFile) {
    $hash, $file = $line -split "\s+", 2
    $name = $file -replace "-windows-x64\.zip$", ""
    $dest = Join-Path $deps $name
    if ((Test-Path $dest) -and -not $Force) { Write-Host "$name already there, skipping"; continue }

    $zip = Join-Path $cache $file
    if (-not (Test-Path $zip) -or (Get-FileHash $zip -Algorithm SHA256).Hash -ne $hash) {
        Write-Host "Downloading $file ..."
        Invoke-WebRequest "$base/$file" -OutFile $zip -UseBasicParsing
    }
    if ((Get-FileHash $zip -Algorithm SHA256).Hash -ne $hash) { throw "Checksum mismatch: $file" }

    if (Test-Path $dest) { Remove-Item -Recurse -Force $dest }
    Write-Host "Extracting $name ..."
    tar.exe -xf $zip -C $deps
    if ($LASTEXITCODE -ne 0) { throw "Extract failed: $file" }
}
& (Join-Path $PSScriptRoot "fetch-binaries.ps1")
Write-Host "Dependencies ready."
