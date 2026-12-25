param(
    [ValidateSet('Build','Run','Check','Core')]
    [string]$Action = 'Build',
    [string]$BuildDir = 'D:\DSH_DATA\temp\rm-visual-1223',
    [string]$OutDir = 'D:\DSH\DSH_MOREN\RM-Command',
    [string]$Toolchain = 'C:\msys64\ucrt64'
)
$ErrorActionPreference = 'Stop'
$bin = Join-Path $Toolchain 'bin'
$oldPath, $oldTmp, $oldTemp = $env:Path, $env:TMP, $env:TEMP
function Invoke-RmProgram([string]$Program, [string[]]$Options) {
    & $Program @Options
    if ($LASTEXITCODE -ne 0) { throw "$Program exited with $LASTEXITCODE" }
}
try {
    if ($Action -eq 'Core') { $BuildDir = Join-Path $BuildDir 'core' }
    $null = New-Item -ItemType Directory -Force -Path $BuildDir,$OutDir
    $BuildDir = (Resolve-Path -LiteralPath $BuildDir).Path
    $OutDir = (Resolve-Path -LiteralPath $OutDir).Path
    $env:Path = "$bin;$oldPath"
    $env:TMP = $env:TEMP = $BuildDir
    $check = if ($Action -in 'Core','Check') { 'ON' } else { 'OFF' }
    $graphics = if ($Action -eq 'Core') { 'OFF' } else { 'ON' }
    Invoke-RmProgram "$bin\cmake.exe" @('-S',$PSScriptRoot,'-B',$BuildDir,'-G','Ninja',
        "-DCMAKE_PREFIX_PATH=$Toolchain","-DCMAKE_CXX_COMPILER=$bin\g++.exe",
        "-DCMAKE_MAKE_PROGRAM=$bin\ninja.exe",'-DCMAKE_BUILD_TYPE=Release',
        "-DRM_GRAPHICS=$graphics","-DRM_CHECK=$check")
    Invoke-RmProgram "$bin\cmake.exe" @('--build',$BuildDir,'--parallel','4')
    if ($check -eq 'ON') {
        Invoke-RmProgram "$bin\ctest.exe" @('--test-dir',$BuildDir,'--output-on-failure')
    }
    if ($Action -eq 'Run') {
        Push-Location -LiteralPath $OutDir
        try { Invoke-RmProgram "$BuildDir\rm_command.exe" @() }
        finally { Pop-Location }
    }
} finally {
    $env:Path, $env:TMP, $env:TEMP = $oldPath, $oldTmp, $oldTemp
}
