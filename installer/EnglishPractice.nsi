Unicode true
!include "MUI2.nsh"
!include "x64.nsh"
Name "English Practice"
OutFile "EnglishPractice-Setup-x64.exe"
InstallDir "$LOCALAPPDATA\Programs\EnglishPractice"
RequestExecutionLevel user
SetCompressor zlib
ShowInstDetails nevershow
VIProductVersion "1.3.0.0"
VIAddVersionKey "ProductName" "English Practice"
VIAddVersionKey "FileDescription" "English Practice offline setup (x64)"
VIAddVersionKey "FileVersion" "1.3.0"
VIAddVersionKey "ProductVersion" "1.3.0"
VIAddVersionKey "LegalCopyright" "Third-party notices included with model data"
!define MUI_ICON "..\client\res\english.ico"
!define MUI_UNICON "..\client\res\english.ico"
!define MUI_WELCOMEPAGE_TEXT "Install English Practice for your Windows account. The 30-day trial includes Family Album lessons, speech models and example recording.$\r$\n$\r$\nPlease close English Practice before continuing. Microsoft Visual C++ x64 runtime libraries are required."
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_RUN "$INSTDIR\EnglishPractice.exe"
!define MUI_FINISHPAGE_SHOWREADME ""
!define MUI_FINISHPAGE_SHOWREADME_TEXT "Create a desktop shortcut"
!define MUI_FINISHPAGE_SHOWREADME_FUNCTION DesktopShortcut
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"
!define APPKEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\VoiceNotesEnglishPractice"
!define ASSETS "app\src\main\assets"

Function .onInit
  ${IfNot} ${RunningX64}
    MessageBox MB_ICONSTOP "English Practice requires 64-bit Windows."
    Abort
  ${EndIf}
  StrCpy $INSTDIR "$LOCALAPPDATA\Programs\EnglishPractice"
  SetRegView 64
  ReadRegDWORD $0 HKLM "SOFTWARE\Microsoft\VisualStudio\14.0\VC\Runtimes\x64" "Installed"
  ${If} $0 != 1
    MessageBox MB_OKCANCEL|MB_ICONINFORMATION "Setup could not confirm the Visual C++ 2015–2022 x64 runtime. Install the Microsoft x64 Redistributable before launching English Practice. Continue with setup?" /SD IDOK IDOK +2
    Abort
  ${EndIf}
FunctionEnd

Function DesktopShortcut
  CreateShortcut "$DESKTOP\English Practice.lnk" "$INSTDIR\EnglishPractice.exe"
FunctionEnd

Section
  SetOutPath "$INSTDIR"
  File "..\bin\EnglishPractice.exe"
  File "..\bin\sherpa-onnx-c-api.dll"
  File "..\bin\onnxruntime.dll"
  File "..\bin\onnxruntime_providers_shared.dll"
  File "..\tests\bride.wav"
  SetOutPath "$INSTDIR\${ASSETS}"
  File "..\..\${ASSETS}\family.txt"
  SetOutPath "$INSTDIR\${ASSETS}\whisper"
  File "..\..\${ASSETS}\whisper\tiny.en-*"
  SetOutPath "$INSTDIR\${ASSETS}\study"
  File /r "..\..\${ASSETS}\study\*"
  SetOutPath "$INSTDIR\${ASSETS}\voice"
  File /r "..\..\${ASSETS}\voice\*"
  SetOutPath "$INSTDIR"
  WriteUninstaller "$INSTDIR\Uninstall.exe"
  CreateShortcut "$SMPROGRAMS\English Practice.lnk" "$INSTDIR\EnglishPractice.exe"
  SetRegView 64
  WriteRegStr HKCU "${APPKEY}" "DisplayName" "English Practice"
  WriteRegStr HKCU "${APPKEY}" "DisplayVersion" "1.3.0"
  WriteRegStr HKCU "${APPKEY}" "DisplayIcon" "$INSTDIR\EnglishPractice.exe"
  WriteRegStr HKCU "${APPKEY}" "InstallLocation" "$INSTDIR"
  WriteRegStr HKCU "${APPKEY}" "UninstallString" '"$INSTDIR\Uninstall.exe"'
  WriteRegDWORD HKCU "${APPKEY}" "NoModify" 1
  WriteRegDWORD HKCU "${APPKEY}" "NoRepair" 1
SectionEnd

Section "Uninstall"
  SetRegView 64
  Delete "$INSTDIR\EnglishPractice.exe"
  Delete "$INSTDIR\sherpa-onnx-c-api.dll"
  Delete "$INSTDIR\onnxruntime.dll"
  Delete "$INSTDIR\onnxruntime_providers_shared.dll"
  Delete "$INSTDIR\bride.wav"
  Delete "$INSTDIR\${ASSETS}\family.txt"
  !include "remove-models.nsh"
  RMDir "$INSTDIR\${ASSETS}"
  RMDir "$INSTDIR\app\src\main"
  RMDir "$INSTDIR\app\src"
  RMDir "$INSTDIR\app"
  Delete "$SMPROGRAMS\English Practice.lnk"
  Delete "$DESKTOP\English Practice.lnk"
  DeleteRegKey HKCU "${APPKEY}"
  Delete "$INSTDIR\Uninstall.exe"
  RMDir "$INSTDIR"
SectionEnd
