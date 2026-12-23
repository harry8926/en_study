@echo off
setlocal
cd /d "%~dp0"
if "%~1"=="" (echo Usage: export.cmd "D:\EnglishPractice" & exit /b 1)
set "out=%~f1"
if exist "%out%" (echo Choose a new destination directory. & exit /b 1)
if not exist bin\EnglishPractice.exe (echo Build EnglishPractice.exe first. & exit /b 1)
set "assets=..\app\src\main\assets"
if not exist "%assets%\study\hubert.onnx" exit /b 1
mkdir "%out%\app\src\main\assets\whisper"
if not exist "%out%\app\src\main\assets\whisper" exit /b 1
set "data=%out%\app\src\main\assets"
copy /Y "bin\EnglishPractice.exe" "%out%\"
if errorlevel 1 exit /b 1
copy /Y "bin\*.dll" "%out%\"
if errorlevel 1 exit /b 1
copy /Y "%assets%\family.txt" "%data%\"
if errorlevel 1 exit /b 1
copy /Y "%assets%\whisper\tiny.en-*" "%data%\whisper\"
if errorlevel 1 exit /b 1
for %%L in (en ru zh) do (
  xcopy "models\%%L" "%out%\english\models\%%L" /I /E /Y /Q || exit /b 1
)
xcopy "%assets%\study" "%data%\study" /I /E /Y /Q
if errorlevel 1 exit /b 1
xcopy "%assets%\voice" "%data%\voice" /I /E /Y /Q
if errorlevel 1 exit /b 1
copy /Y "tests\bride.wav" "%out%\"
if errorlevel 1 exit /b 1
echo Ready: "%out%\EnglishPractice.exe"
