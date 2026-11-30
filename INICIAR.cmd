@echo off
setlocal
set "demoCarpeta=%~dp0"
if not exist "%demoCarpeta%Galaga3D.exe" set "demoCarpeta=%~dp0dist\Galaga3D-Demo2\"
if not exist "%demoCarpeta%Galaga3D.exe" (
    echo Extrae la carpeta completa del ZIP de la Demo 2 o ejecuta build-demo.cmd desde el codigo fuente.
    pause
    exit /b 1
)
pushd "%demoCarpeta%"
start "" "%demoCarpeta%Galaga3D.exe"
popd
