@echo off
rem Fetch dependencies, build app + tests with MSVC, run the tests. Run from anywhere.
setlocal
for /f "usebackq delims=" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS=%%i"
if not defined VS (echo Visual Studio with C++ tools not found & exit /b 1)
call "%VS%\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
cd /d "%~dp0"
powershell -NoProfile -ExecutionPolicy Bypass -File ..\scripts\fetch-deps.ps1 || exit /b 1
cmake --preset windows || exit /b 1
cmake --build --preset windows || exit /b 1
ctest --preset windows || exit /b 1
echo BUILD OK: %~dp0build\windows\fitness_app.exe
