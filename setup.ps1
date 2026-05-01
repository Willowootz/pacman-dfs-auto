# setup.ps1 - one-time toolchain bootstrap for the Pac-Man project.
#
# Downloads:
#   * w64devkit (portable MinGW-w64: g++, gdb, make, ...).  Distributed
#     as a self-extracting 7-zip executable; we invoke it with `-y -o<dir>`
#     so it extracts silently.
#   * raylib official MinGW precompiled binaries (a normal .zip).
#
# Both are extracted into tools\.  Re-running the script is safe; it
# skips downloads when the destinations already look populated.

$ErrorActionPreference = 'Stop'
$ProjectRoot = Split-Path -Parent $MyInvocation.MyCommand.Path
$ToolsDir    = Join-Path $ProjectRoot 'tools'
New-Item -ItemType Directory -Force -Path $ToolsDir | Out-Null

# Pinned fallback versions if the GitHub API call fails.
$W64DEVKIT_FALLBACK = @{
    Tag = 'v2.7.0'
    Url = 'https://github.com/skeeto/w64devkit/releases/download/v2.7.0/w64devkit-x64-2.7.0.7z.exe'
}
$RAYLIB_FALLBACK = @{
    Tag = '6.0'
    Url = 'https://github.com/raysan5/raylib/releases/download/6.0/raylib-6.0_win64_mingw-w64.zip'
}

function Get-LatestAssetUrl {
    param([string]$Repo, [string]$AssetPattern, [hashtable]$Fallback)
    try {
        $api = "https://api.github.com/repos/$Repo/releases/latest"
        $headers = @{ 'User-Agent' = 'pacman-setup-script' }
        $release = Invoke-RestMethod -Uri $api -Headers $headers -TimeoutSec 20
        $asset = $release.assets | Where-Object { $_.name -like $AssetPattern } | Select-Object -First 1
        if ($asset) {
            return @{ Tag = $release.tag_name; Url = $asset.browser_download_url; Name = $asset.name }
        }
    } catch {
        Write-Host "  (GitHub API call failed for $Repo, using fallback)" -ForegroundColor Yellow
    }
    return @{ Tag = $Fallback.Tag; Url = $Fallback.Url; Name = (Split-Path -Leaf $Fallback.Url) }
}

function Download-File {
    param([string]$Url, [string]$Dest)
    Write-Host "  -> $Url"
    & curl.exe -L --fail --retry 3 -o $Dest $Url
    if ($LASTEXITCODE -ne 0) {
        throw "curl failed downloading $Url"
    }
}

# ---- w64devkit -------------------------------------------------------------

$W64Dest = Join-Path $ToolsDir 'w64devkit'
$GxxExe  = Join-Path $W64Dest 'bin\g++.exe'

if (Test-Path $GxxExe) {
    Write-Host "[1/2] w64devkit already installed (skipping)" -ForegroundColor Green
} else {
    Write-Host "[1/2] Downloading w64devkit (~60 MB)..." -ForegroundColor Cyan
    # Match the x64 self-extractor; ignore the x86 build and source.tar.
    $w64 = Get-LatestAssetUrl -Repo 'skeeto/w64devkit' `
                              -AssetPattern 'w64devkit-x64-*.7z.exe' `
                              -Fallback $W64DEVKIT_FALLBACK
    Write-Host "  version: $($w64.Tag)"
    $sfx = Join-Path $ToolsDir $w64.Name
    Download-File -Url $w64.Url -Dest $sfx
    Write-Host "  Extracting (silent self-extractor)..."
    # The 7-Zip SFX accepts -y (assume yes) and -o<dir> (output directory).
    # The archive contains a top-level "w64devkit" folder, so extracting
    # into $ToolsDir produces $ToolsDir\w64devkit\bin\g++.exe etc.
    $proc = Start-Process -FilePath $sfx -ArgumentList @('-y', "-o$ToolsDir") -Wait -PassThru -NoNewWindow
    if ($proc.ExitCode -ne 0) {
        throw "w64devkit extractor exited $($proc.ExitCode)"
    }
    Remove-Item $sfx
    if (-not (Test-Path $GxxExe)) {
        throw "w64devkit extraction did not produce $GxxExe"
    }
    Write-Host "  installed to: $W64Dest" -ForegroundColor Green
}

# ---- raylib ---------------------------------------------------------------

$RaylibDest = Join-Path $ToolsDir 'raylib'
$RaylibHdr  = Join-Path $RaylibDest 'include\raylib.h'

if (Test-Path $RaylibHdr) {
    Write-Host "[2/2] raylib already installed (skipping)" -ForegroundColor Green
} else {
    Write-Host "[2/2] Downloading raylib (~2 MB)..." -ForegroundColor Cyan
    $rl = Get-LatestAssetUrl -Repo 'raysan5/raylib' `
                             -AssetPattern 'raylib-*_win64_mingw-w64.zip' `
                             -Fallback $RAYLIB_FALLBACK
    Write-Host "  version: $($rl.Tag)"
    $zip = Join-Path $ToolsDir $rl.Name
    Download-File -Url $rl.Url -Dest $zip
    Write-Host "  Extracting..."
    $stage = Join-Path $ToolsDir 'raylib_stage'
    if (Test-Path $stage) { Remove-Item -Recurse -Force $stage }
    Expand-Archive -Path $zip -DestinationPath $stage -Force
    # Zip contains raylib-<ver>_win64_mingw-w64\{include,lib,...}.
    # Move that single inner folder to tools\raylib\.
    $inner = Get-ChildItem $stage -Directory | Select-Object -First 1
    if (-not $inner) { throw "Unexpected raylib zip layout" }
    if (Test-Path $RaylibDest) { Remove-Item -Recurse -Force $RaylibDest }
    Move-Item $inner.FullName $RaylibDest
    Remove-Item -Recurse -Force $stage
    Remove-Item $zip
    if (-not (Test-Path $RaylibHdr)) {
        throw "raylib extraction did not produce $RaylibHdr"
    }
    Write-Host "  installed to: $RaylibDest" -ForegroundColor Green
}

Write-Host ""
Write-Host "Setup complete!" -ForegroundColor Green
Write-Host "Next:  build.bat   (or 'Ctrl+Shift+B' in VS Code)"
Write-Host "Then:  run.bat     (or F5 to debug)"
