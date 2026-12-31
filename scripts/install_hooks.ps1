# Install the LamaRaw pre-push privacy hook using Git Bash on Windows.
# Usage: powershell -NoProfile -ExecutionPolicy Bypass -File .\scripts\install_hooks.ps1
$ErrorActionPreference = 'Stop'

$installer = Join-Path $PSScriptRoot 'install_hooks.sh'
if (-not (Test-Path -LiteralPath $installer -PathType Leaf)) {
    [Console]::Error.WriteLine('install_hooks: scripts/install_hooks.sh is missing.')
    exit 1
}

$candidates = New-Object System.Collections.Generic.List[string]

# Locate Git Bash relative to the installed Git executable.
$git = Get-Command git.exe -ErrorAction SilentlyContinue
if (-not $git) { $git = Get-Command git -ErrorAction SilentlyContinue }
if ($git) {
    $gitDir = Split-Path -Parent $git.Source
    foreach ($relative in @('..\bin\bash.exe', '..\..\bin\bash.exe', 'bash.exe', '..\usr\bin\bash.exe')) {
        $candidates.Add((Join-Path $gitDir $relative))
    }
    $execPath = & $git.Source --exec-path 2>$null
    if ($LASTEXITCODE -eq 0 -and $execPath) {
        $candidates.Add((Join-Path $execPath '..\..\..\bin\bash.exe'))
        $candidates.Add((Join-Path $execPath '..\..\..\..\bin\bash.exe'))
    }
}
foreach ($base in @($env:ProgramFiles, ${env:ProgramFiles(x86)}, $env:LOCALAPPDATA)) {
    if ($base) {
        $candidates.Add((Join-Path $base 'Git\bin\bash.exe'))
        $candidates.Add((Join-Path $base 'Programs\Git\bin\bash.exe'))
    }
}

$bash = $null
foreach ($candidate in $candidates) {
    if (Test-Path -LiteralPath $candidate -PathType Leaf) {
        $resolved = (Resolve-Path -LiteralPath $candidate).Path
        # Never use the WSL launcher.
        if ($env:SystemRoot -and $resolved.StartsWith($env:SystemRoot, [StringComparison]::OrdinalIgnoreCase)) {
            continue
        }
        if ($resolved -match '\\WindowsApps\\') { continue }
        $bash = $resolved
        break
    }
}
if (-not $bash) {
    [Console]::Error.WriteLine('install_hooks: Git Bash was not found. Install Git for Windows.')
    exit 1
}

& $bash ($installer -replace '\\', '/')
exit $LASTEXITCODE
