param(
    [ValidateSet('Configure', 'Build', 'Check', 'Run', 'Window')]
    [string]$Action = 'Check',
    [ValidateSet('ucrt64-debug', 'ucrt64-console')]
    [string]$Preset = 'ucrt64-debug',
    [switch]$AutoClose
)

$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest

# Use the installed UCRT64 tools only for this process and its children.
$toolchainBin = 'C:\msys64\ucrt64\bin'
$projectDir = Split-Path -Parent $PSScriptRoot
$sourceDir = $projectDir
$buildDir = Join-Path $projectDir "build\$Preset"
$previousPath = $env:Path
$locationPushed = $false

function Invoke-Checked {
    param([string]$Program, [string[]]$Arguments)
    & $Program @Arguments
    if ($LASTEXITCODE -ne 0) {
        throw "$Program exited with code $LASTEXITCODE."
    }
}

try {
    foreach ($name in @('g++.exe', 'cmake.exe', 'ninja.exe', 'ctest.exe')) {
        if (-not (Test-Path -LiteralPath (Join-Path $toolchainBin $name))) {
            throw "Required installed tool is missing: $toolchainBin\$name"
        }
    }
    $env:Path = "$toolchainBin;$previousPath"
    Push-Location -LiteralPath $sourceDir
    $locationPushed = $true

    Invoke-Checked -Program "$toolchainBin\cmake.exe" -Arguments @('--preset', $Preset)
    if ($Action -ne 'Configure') {
        Invoke-Checked -Program "$toolchainBin\cmake.exe" -Arguments @('--build', '--preset', $Preset, '--parallel', '2')
    }
    if ($Action -eq 'Check') {
        Invoke-Checked -Program "$toolchainBin\ctest.exe" -Arguments @('--preset', $Preset)
    }
    if ($Action -eq 'Run' -or $Action -eq 'Window') {
        Set-Location -LiteralPath $buildDir
        if ($Preset -eq 'ucrt64-console') {
            Invoke-Checked -Program (Join-Path $buildDir 'cpp_environment_check.exe') -Arguments @()
        } else {
            $runArguments = @()
            if ($AutoClose) { $runArguments = @('--demo') }
            Invoke-Checked -Program (Join-Path $buildDir 'raylib_environment_check.exe') -Arguments $runArguments
        }
    }
} finally {
    if ($locationPushed) { Pop-Location }
    $env:Path = $previousPath
}
