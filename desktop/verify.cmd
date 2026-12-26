@echo off
setlocal
pushd "%~dp0"
set "CSC=%SystemRoot%\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
if not exist "%CSC%" set "CSC=%SystemRoot%\Microsoft.NET\Framework\v4.0.30319\csc.exe"
if not exist "%CSC%" goto fail
if not exist build mkdir build
"%CSC%" /nologo /codepage:65001 /optimize+ /target:winexe /r:System.Web.Extensions.dll /out:build\FocusGuard.exe FocusGuard.cs || goto fail
"%CSC%" /nologo /codepage:65001 /optimize+ /main:Checks /r:System.Web.Extensions.dll /out:build\Checks.exe FocusGuard.cs Checks.cs || goto fail
echo Simulated device states only. No screen overlay or network connection.
build\Checks.exe --ui --replay ..\tests\guard.jsonl || goto fail
popd
if /i not "%~1"=="--batch" pause
exit /b 0
:fail
echo FAILED. Check the .NET Framework compiler and extracted files.
popd
if /i not "%~1"=="--batch" pause
exit /b 1
