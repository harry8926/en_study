@echo off
setlocal
cd /d "%~dp0"
set "compiler=makensis.exe"
if exist "%ProgramFiles(x86)%\NSIS\makensis.exe" set "compiler=%ProgramFiles(x86)%\NSIS\makensis.exe"
call ..\build.cmd || exit /b 1
"%compiler%" "%~dp0EnglishPractice.nsi" || exit /b 1
