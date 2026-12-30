@echo off
setlocal
cd /d "%~dp0" || exit /b 1
if not defined PS3VM set "PS3VM=%CD%\..\..\work"
if exist "%PS3VM%\base.img" (
    python build_vm.py "%PS3VM%"
) else (
    wsl.exe --cd . -e bash -lc "make -j4 pkg"
)
if errorlevel 1 exit /b 1
echo Compilado: build\tres-caidas-ps3.pkg
