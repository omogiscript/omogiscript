# Installs the newest OmogiScript build (nightlies included) for Windows x64.
& {
    $ErrorActionPreference = 'Stop'
    $ProgressPreference = 'SilentlyContinue'
    [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
    $repo = 'omogiscript/omogiscript'
    $dest = Join-Path $env:LOCALAPPDATA 'Programs\OmogiScript'

    # The newest release by publish time: several nightlies can share a date, so neither names nor list order do.
    $tag = $null
    try {
        $releases = Invoke-RestMethod "https://api.github.com/repos/$repo/releases?per_page=30" -UseBasicParsing
        $tag = ($releases | Where-Object { -not $_.draft } | Sort-Object published_at -Descending |
            Select-Object -First 1).tag_name
    } catch { }
    if (-not $tag) {
        # The API limits anonymous requests; the feed does not.
        [xml]$feed = (Invoke-WebRequest "https://github.com/$repo/releases.atom" -UseBasicParsing).Content
        $entry = $feed.feed.entry | Sort-Object updated -Descending | Select-Object -First 1
        if ($entry.link.href -notmatch '/releases/tag/(.+)$') { throw 'Could not find a release.' }
        $tag = $Matches[1]
    }
    $name = "omogiscript-$tag-windows-x64.zip"
    $url = "https://github.com/$repo/releases/download/$tag"
    $tmp = Join-Path $env:TEMP ([guid]::NewGuid())
    New-Item -ItemType Directory $tmp | Out-Null
    try {
        Write-Host "Downloading $tag..."
        Invoke-WebRequest "$url/$name" -OutFile "$tmp\$name" -UseBasicParsing
        Invoke-WebRequest "$url/SHA256SUMS.txt" -OutFile "$tmp\sums.txt" -UseBasicParsing
        $line = Get-Content "$tmp\sums.txt" | Where-Object { $_.EndsWith($name) }
        if (-not $line -or (Get-FileHash "$tmp\$name").Hash -ne ($line -split '\s+')[0]) {
            throw 'Checksum verification failed.'
        }
        Expand-Archive "$tmp\$name" "$tmp\x"
        $root = (Get-ChildItem "$tmp\x" -Recurse -Filter oms.exe | Select-Object -First 1).DirectoryName
        if (-not $root) { throw 'oms.exe not found in the download.' }
        if ((Test-Path $dest) -and -not (Test-Path "$dest\version.json")) {
            throw "$dest exists and is not an OmogiScript install."
        }
        if (Test-Path $dest) { Remove-Item $dest -Recurse -Force }
        New-Item -ItemType Directory (Split-Path $dest) -Force | Out-Null
        Move-Item $root $dest
    } finally {
        Remove-Item $tmp -Recurse -Force -ErrorAction SilentlyContinue
    }

    $path = [Environment]::GetEnvironmentVariable('Path', 'User')
    if (($path -split ';') -notcontains $dest) {
        [Environment]::SetEnvironmentVariable('Path', "$path;$dest", 'User')
    }
    [Environment]::SetEnvironmentVariable('OMOGISCRIPT_ROOT', $dest, 'User')
    $env:Path += ";$dest"
    $env:OMOGISCRIPT_ROOT = $dest
    & "$dest\oms.exe" --version

    if ($tag -like 'nightly-*') {
        Write-Host 'This is a nightly build: expect changes and some bugs.'
        Write-Host 'Run "oms update" to get the latest fixes and features.'
    }

    # Running scripts needs nothing else. Native builds (--make) need a C++ compiler.
    if (-not (Get-Command clang++, g++, link -ErrorAction SilentlyContinue)) {
        $id = 'BrechtSanders.WinLibs.POSIX.UCRT'
        if ((Get-Command winget -ErrorAction SilentlyContinue) -and
            (Read-Host "Install a C++ compiler (WinLibs, a large download) for --make? [y/N]") -eq 'y') {
            winget install -e --id $id
            Write-Host 'Open a new terminal before using --make.'
        } else {
            Write-Host "For --make, later run: winget install -e --id $id"
        }
    }
}
