@echo off
setlocal
cd /d "%~dp0"
set "WSLPATH=/mnt/c/Users/Usuario/Documents/Tres Caidas DC Source Code/tres-caidas-ps3"
echo Building Tres Caidas PS3 port via WSL...
wsl -d Ubuntu -e bash -l -c "cd '%WSLPATH%' && make"
if errorlevel 1 (
    echo Build failed.
    exit /b 1
)
echo Build OK. Artifact: tres-caidas-ps3.self
endlocal