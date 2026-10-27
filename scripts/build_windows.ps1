# Run from PowerShell on Windows 10/11 x64. Installs frozen dependencies, tests,
# and produces an unsigned portable onedir distribution, not a fake .exe stub.
[CmdletBinding()]
param([switch]$SkipTests)
$ErrorActionPreference = 'Stop'
if ($env:OS -ne 'Windows_NT') { throw 'Build on Windows x64; cross-compilation is not supported.' }
if (-not (Get-Command uv -ErrorAction SilentlyContinue)) {
    throw 'Install uv first: py -3.12 -m pip install uv'
}
$projectDirectory = Split-Path -Parent $PSScriptRoot
Push-Location $projectDirectory
try {
    uv sync --frozen --python 3.12 --extra media --extra dev
    if ($LASTEXITCODE -ne 0) { throw 'Dependency installation failed.' }
    uv run --frozen --extra media --extra dev python -c 'import struct; assert struct.calcsize("P") == 8, "Python x64 is required"'
    if ($LASTEXITCODE -ne 0) { throw 'Python x64 is required.' }
    if (-not $SkipTests) {
        $previousQtPlatform = $env:QT_QPA_PLATFORM
        $env:QT_QPA_PLATFORM = 'offscreen'
        try {
            uv run --frozen --extra media --extra dev pytest -q
            if ($LASTEXITCODE -ne 0) { throw 'Tests failed; no release was built.' }
        } finally {
            $env:QT_QPA_PLATFORM = $previousQtPlatform
        }
    }
    uv run --frozen --extra media --extra dev pyinstaller --clean --noconfirm CommentFlow.spec
    if ($LASTEXITCODE -ne 0) { throw 'PyInstaller failed.' }
    $exePath = Join-Path $projectDirectory 'dist\CommentFlow AI\CommentFlow AI.exe'
    if (-not (Test-Path $exePath)) { throw 'Expected executable was not produced.' }
    $previousQtPlatform = $env:QT_QPA_PLATFORM
    $env:QT_QPA_PLATFORM = 'offscreen'
    try {
        $smoke = Start-Process -FilePath $exePath -ArgumentList '--smoke-test' -PassThru
        if (-not $smoke.WaitForExit(60000)) {
            $smoke.Kill()
            throw 'Packaged application startup timed out.'
        }
        if ($smoke.ExitCode -ne 0) { throw 'Packaged application smoke test failed.' }
    } finally {
        $env:QT_QPA_PLATFORM = $previousQtPlatform
    }
    $archivePath = Join-Path $projectDirectory 'dist\CommentFlow-AI-windows-x64.zip'
    Compress-Archive -Path (Join-Path $projectDirectory 'dist\CommentFlow AI') -DestinationPath $archivePath -Force
    Write-Host "Created $archivePath"
    Write-Host 'FFmpeg and FFprobe are external prerequisites; see README.md.'
} finally {
    Pop-Location
}
