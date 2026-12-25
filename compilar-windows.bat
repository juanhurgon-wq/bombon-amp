@echo off
REM ============================================================
REM  JH Hurtado - compilacion en Windows con un clic
REM  Requisitos (gratis): Visual Studio 2022 Community con
REM  "Desarrollo para escritorio con C++" y CMake (viene con VS
REM  o desde cmake.org). Necesita internet la primera vez para
REM  descargar JUCE.
REM ============================================================
setlocal
cd /d %~dp0

where cmake >nul 2>nul
if errorlevel 1 (
  echo [ERROR] No encuentro cmake en el PATH.
  echo Instala CMake desde https://cmake.org/download/ marcando
  echo "Add CMake to the system PATH" y vuelve a ejecutar esto.
  pause
  exit /b 1
)

echo Configurando proyecto...
cmake -S . -B build -A x64
if errorlevel 1 goto :error

echo Compilando Release (tarda unos minutos la primera vez)...
cmake --build build --config Release
if errorlevel 1 goto :error

set "VST3=build\JHHurtado_artefacts\Release\VST3\JH Hurtado.vst3"
if not exist "%VST3%" (
  echo [ERROR] No se encontro el .vst3 generado.
  goto :error
)

echo.
echo Plugin compilado: %VST3%
echo.
set /p COPIAR=Quieres copiarlo ahora a C:\Program Files\Common Files\VST3 ? (S/N):
if /i "%COPIAR%"=="S" (
  echo Copiando... Windows puede pedir permiso de administrador.
  powershell -Command "Start-Process powershell -Verb RunAs -ArgumentList '-Command Copy-Item -Recurse -Force ''%CD%\%VST3%'' ''C:\Program Files\Common Files\VST3\'''"
  echo Hecho. Abre Reaper, ve a Options ^> Preferences ^> Plug-ins ^> VST
  echo y pulsa "Re-scan". Luego busca "JH Hurtado" en FX.
) else (
  echo Copialo tu a mano a C:\Program Files\Common Files\VST3
  echo y en Reaper pulsa Re-scan en Preferences ^> Plug-ins ^> VST.
)
pause
exit /b 0

:error
echo.
echo [ERROR] La compilacion fallo. Revisa los mensajes de arriba:
echo lo mas comun es que falte Visual Studio con C++ o internet.
pause
exit /b 1
