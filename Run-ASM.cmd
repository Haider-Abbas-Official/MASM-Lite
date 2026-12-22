@echo off
setlocal DisableDelayedExpansion
pushd "%~dp0" || exit /b 1
set "PATH=%CD%\tools;%SystemRoot%\System32;%SystemRoot%"
set "ML="
set "LINK="
set "_LINK_="
set "LIB=%CD%\tools"
set "INCLUDE=%CD%\tools"
set "SOURCE=%CD%\Sample.asm"
if not "%~1"=="" set "SOURCE=%~f1"
if not exist Build mkdir Build
echo [1/3] Assembling "%SOURCE%"
tools\ml.exe /nologo /c /coff /Itools /FoBuild\console.obj "%SOURCE%"
if errorlevel 1 goto failed
echo [2/3] Linking Irvine32
tools\link.exe /nologo /subsystem:console /machine:x86 /libpath:tools /out:Build\console.exe Build\console.obj Irvine32.lib kernel32.lib user32.lib
if errorlevel 1 goto failed
echo [3/3] Program output
echo.
Build\console.exe
echo.
echo Exit code %errorlevel%
goto end
:failed
echo Build failed. See the error above.
:end
pause
popd
