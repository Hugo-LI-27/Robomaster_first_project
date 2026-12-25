@echo off
setlocal
pushd "%~dp0" || exit /b 1
if exist "build.ps1" (
    rem Source tree: build with the same UCRT64 tools as the tests.
    powershell.exe -NoProfile -File ".\build.ps1" Run
) else (
    rem Local build: use the installed runtime without copying any DLLs.
    set "PATH=C:\msys64\ucrt64\bin;%PATH%"
    if /I "%~1"=="--demo" (
        start "" /wait /normal ".\rm_command.exe" --demo
    ) else (
        start "" /normal ".\rm_command.exe"
    )
)
set "result=%errorlevel%"
popd
if not "%result%"=="0" pause
exit /b %result%
