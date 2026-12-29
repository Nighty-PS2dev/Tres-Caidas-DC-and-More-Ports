@echo off
setlocal
cd /d "%~dp0" || exit /b 1
wsl.exe --cd . -e bash -lc "make -j4"
if errorlevel 1 (
    echo Revisa WSL, make, PS3DEV y PSL1GHT.
    exit /b 1
)
echo Compilado: build\tres-caidas-ps3.self
