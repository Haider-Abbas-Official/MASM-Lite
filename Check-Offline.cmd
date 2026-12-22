@echo off
setlocal
pushd "%~dp0" || exit /b 1
set "PATH=%CD%\tools;%SystemRoot%\System32;%SystemRoot%"
set "ML="
set "LINK="
set "_LINK_="
set "INCLUDE=%CD%\tools"
set "LIB=%CD%\tools"
if not exist Build mkdir Build
echo [1/3] Checking Microsoft MASM
tools\ml.exe /nologo /c /coff /Itools /FoBuild\verify.obj Examples\Check.asm
if errorlevel 1 goto fail
echo [2/3] Checking Microsoft LINK and Irvine32
tools\link.exe /nologo /subsystem:console /machine:x86 /libpath:tools /out:Build\verify.exe Build\verify.obj Irvine32.lib kernel32.lib user32.lib
if errorlevel 1 goto fail
echo [3/3] Running x86 program. Expected output is 30.
Build\verify.exe
if not "%errorlevel%"=="30" goto fail
echo PASS - program returned 30. Check that 30 also appeared above.
goto done
:fail
echo FAIL - expected successful assembly, linking and a program exit code of 30.
:done
pause
popd
