@echo off
setlocal
cd /d "%~dp0"
if defined VS100COMNTOOLS call "%VS100COMNTOOLS%vsvars32.bat"
if not exist "%SystemRoot%\Microsoft.NET\Framework\v4.0.30319\MSBuild.exe" (
  echo Install Visual Studio 2010 SP1 with Visual C++ x64 tools and .NET 4.
  exit /b 1
)
"%SystemRoot%\Microsoft.NET\Framework\v4.0.30319\MSBuild.exe" EnglishServer.vcxproj /t:Build /p:Configuration=Release /p:Platform=x64 /m || exit /b 1
