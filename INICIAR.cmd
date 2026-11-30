@echo off
setlocal
set "demoCarpeta=%~dp0"
if not exist "%demoCarpeta%Galaga3D.exe" set "demoCarpeta=%~dp0dist\Galaga3D-TrabajoFinal\"
if not exist "%demoCarpeta%Galaga3D.exe" (
    echo Extrae la carpeta completa del trabajo final o ejecuta build-demo.cmd desde el codigo fuente.
    pause
    exit /b 1
)
pushd "%demoCarpeta%"
start "" "%demoCarpeta%Galaga3D.exe"
popd
