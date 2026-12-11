#Requires -Version 5.1
<#
.SYNOPSIS
    Installs the repository's tracked pre-commit hook into .git/hooks.
.DESCRIPTION
    Copies scripts/hooks/pre-commit to .git/hooks/pre-commit with LF endings and,
    on POSIX hosts, marks it executable. Safe to re-run after a fresh clone.
.EXAMPLE
    pwsh ./scripts/setup-hooks.ps1
#>
[CmdletBinding()]
param()

$ErrorActionPreference = 'Stop'

$repoRoot = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$gitDir = Join-Path $repoRoot '.git'
if (-not (Test-Path -LiteralPath $gitDir -PathType Container)) {
    throw "No .git directory found at '$repoRoot'. Run this from a cloned repository."
}

$source = Join-Path (Join-Path $PSScriptRoot 'hooks') 'pre-commit'
if (-not (Test-Path -LiteralPath $source -PathType Leaf)) {
    throw "Hook template not found: $source"
}

$hooksDir = Join-Path $gitDir 'hooks'
$target = Join-Path $hooksDir 'pre-commit'
New-Item -ItemType Directory -Force -Path $hooksDir | Out-Null

$content = [System.IO.File]::ReadAllText($source) -replace "`r`n", "`n"
$utf8NoBom = New-Object System.Text.UTF8Encoding($false)
[System.IO.File]::WriteAllText($target, $content, $utf8NoBom)

if ($PSVersionTable.PSVersion.Major -ge 6 -and ($IsLinux -or $IsMacOS)) {
    & chmod +x $target
}

Write-Host "Installed pre-commit hook: $target"

if (-not (Get-Command gitleaks -ErrorAction SilentlyContinue)) {
    Write-Warning 'gitleaks is not on PATH. Install it from https://github.com/gitleaks/gitleaks#installing; the hook blocks commits until it is available.'
}
if (-not (Get-Command npm -ErrorAction SilentlyContinue)) {
    Write-Warning 'npm is not on PATH. The frontend lint step will fail once src/frontend/package.json exists.'
}
