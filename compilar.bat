@echo off
setlocal
cd /d "%~dp0"
windres recursos\consola.rc -O coff -o recursos\consola.o
if errorlevel 1 goto error
g++ -std=c++17 -O2 -Wall -static -o simulador.exe src\*.cpp recursos\consola.o
if errorlevel 1 goto error
windres recursos\grafico.rc -O coff -o recursos\grafico.o
if errorlevel 1 goto error
g++ -std=c++17 -O2 -Wall -static -mwindows -o simulador-grafico.exe interfaz\*.cpp src\bloques.cpp src\buddy.cpp src\generador.cpp src\primer_ajuste.cpp src\simulador.cpp recursos\grafico.o -ldwmapi
if errorlevel 1 goto error
echo Listo: simulador.exe y simulador-grafico.exe
exit /b 0
:error
echo.
echo No compilo. Revisa los errores de arriba.
exit /b 1
