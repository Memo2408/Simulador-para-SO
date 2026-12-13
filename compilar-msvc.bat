@echo off
setlocal
cd /d "%~dp0"
set "VCVARS=%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
if not exist "%VCVARS%" (
    echo No se encontro el compilador de Microsoft. Hacen falta las Build Tools 2022 con C++.
    exit /b 1
)
call "%VCVARS%" > nul
if not exist obj mkdir obj
set OPCIONES=/nologo /std:c++17 /utf-8 /EHsc /O2 /MT /W3 /DNOMINMAX /D_CRT_SECURE_NO_WARNINGS
rc /nologo /foobj\consola.res recursos\consola.rc
if errorlevel 1 exit /b 1
cl %OPCIONES% /Foobj\ /Fesimulador.exe src\*.cpp obj\consola.res
if errorlevel 1 exit /b 1
rc /nologo /foobj\grafico.res recursos\grafico.rc
if errorlevel 1 exit /b 1
cl %OPCIONES% /Foobj\ /Fesimulador-grafico.exe interfaz\*.cpp src\bloques.cpp src\buddy.cpp src\generador.cpp src\primer_ajuste.cpp src\simulador.cpp obj\grafico.res /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib dwmapi.lib
if errorlevel 1 exit /b 1
echo Listo: simulador.exe y simulador-grafico.exe
