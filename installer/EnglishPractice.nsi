Unicode true
!include "MUI2.nsh"
!include "x64.nsh"
Name "English Practice"
!ifdef ENCRYPTED_MODELS
OutFile "EnglishPractice-Setup-encrypted-x64.exe"
!else
OutFile "EnglishPractice-Setup-x64.exe"
!endif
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
!ifdef ENCRYPTED_MODELS
!define MUI_WELCOMEPAGE_TEXT "Encrypted models require offline activation. Export a model request from License after installation. The Microsoft Visual C++ x64 runtime is required."
!else
!define MUI_WELCOMEPAGE_TEXT "Install English Practice for your Windows account. The 30-day trial includes Family Album lessons, speech models and example recording.$\r$\n$\r$\nPlease close English Practice before continuing. Microsoft Visual C++ x64 runtime libraries are required."
!endif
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
  SetOutPath "$INSTDIR\english\models\en"
  File "..\models\en\cmudict.dict"
  File "..\models\en\LICENSE.cmudict"
  SetOutPath "$INSTDIR\english\models\ru\asr"
  File "..\models\ru\asr\README.md"
  File "..\models\ru\asr\decoder.onnx"
  File "..\models\ru\asr\encoder.int8.onnx"
  File "..\models\ru\asr\joiner.int8.onnx"
  File "..\models\ru\asr\tokens.txt"
  SetOutPath "$INSTDIR\english\models\ru"
  File "..\models\ru\MODEL_CARD"
  File "..\models\ru\family.txt"
  File "..\models\ru\readings.idx"
  File "..\models\ru\ru_RU-irina-medium.onnx"
  File "..\models\ru\tokens.txt"
  SetOutPath "$INSTDIR\english\models\zh\asr"
  File "..\models\zh\asr\model.int8.onnx"
  File "..\models\zh\asr\tokens.txt"
  SetOutPath "$INSTDIR\english\models\zh"
  File "..\models\zh\MODEL_CARD"
  File "..\models\zh\family.txt"
  File "..\models\zh\readings.idx"
  File "..\models\zh\pinyin.txt"
  File "..\models\zh\tokens.txt"
  File "..\models\zh\variants.txt"
  File "..\models\zh\zh_CN-huayan-medium.onnx"
  SetOutPath "$INSTDIR\${ASSETS}\whisper"
!ifdef ENCRYPTED_MODELS
  File /x "*.onnx" /x "*.enc" "..\..\${ASSETS}\whisper\tiny.en-*"
  File "${ENCRYPTED_MODELS}\whisper\tiny.en-encoder.int8.onnx.enc"
  Delete "$INSTDIR\${ASSETS}\whisper\tiny.en-encoder.int8.onnx"
  File "${ENCRYPTED_MODELS}\whisper\tiny.en-decoder.int8.onnx.enc"
  Delete "$INSTDIR\${ASSETS}\whisper\tiny.en-decoder.int8.onnx"
!else
  File /x "*.enc" "..\..\${ASSETS}\whisper\tiny.en-*"
  Delete "$INSTDIR\${ASSETS}\whisper\tiny.en-encoder.int8.onnx.enc"
  Delete "$INSTDIR\${ASSETS}\whisper\tiny.en-decoder.int8.onnx.enc"
!endif
  SetOutPath "$INSTDIR\${ASSETS}\study"
!ifdef ENCRYPTED_MODELS
  File /r /x "*.onnx" /x "*.enc" "..\..\${ASSETS}\study\*"
  File "${ENCRYPTED_MODELS}\study\hubert.onnx.enc"
  Delete "$INSTDIR\${ASSETS}\study\hubert.onnx"
!else
  File /r /x "*.enc" "..\..\${ASSETS}\study\*"
  Delete "$INSTDIR\${ASSETS}\study\hubert.onnx.enc"
!endif
  SetOutPath "$INSTDIR\${ASSETS}\voice"
!ifdef ENCRYPTED_MODELS
  File /r /x "*.onnx" /x "*.enc" "..\..\${ASSETS}\voice\*"
  File "${ENCRYPTED_MODELS}\voice\en_US-libritts-high.onnx.enc"
  Delete "$INSTDIR\${ASSETS}\voice\en_US-libritts-high.onnx"
!else
  File /r /x "*.enc" "..\..\${ASSETS}\voice\*"
  Delete "$INSTDIR\${ASSETS}\voice\en_US-libritts-high.onnx.enc"
!endif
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
  Delete "$INSTDIR\${ASSETS}\whisper\tiny.en-encoder.int8.onnx.enc"
  Delete "$INSTDIR\${ASSETS}\whisper\tiny.en-decoder.int8.onnx.enc"
  Delete "$INSTDIR\${ASSETS}\study\hubert.onnx.enc"
  Delete "$INSTDIR\${ASSETS}\voice\en_US-libritts-high.onnx.enc"
  Delete "$INSTDIR\english\models\ru\MODEL_CARD"
  Delete "$INSTDIR\english\models\ru\family.txt"
  Delete "$INSTDIR\english\models\ru\readings.idx"
  Delete "$INSTDIR\english\models\ru\ru_RU-irina-medium.onnx"
  Delete "$INSTDIR\english\models\ru\tokens.txt"
  Delete "$INSTDIR\english\models\ru\asr\README.md"
  Delete "$INSTDIR\english\models\ru\asr\decoder.onnx"
  Delete "$INSTDIR\english\models\ru\asr\encoder.int8.onnx"
  Delete "$INSTDIR\english\models\ru\asr\joiner.int8.onnx"
  Delete "$INSTDIR\english\models\ru\asr\tokens.txt"
  RMDir "$INSTDIR\english\models\ru\asr"
  RMDir "$INSTDIR\english\models\ru"
  Delete "$INSTDIR\english\models\zh\MODEL_CARD"
  Delete "$INSTDIR\english\models\zh\family.txt"
  Delete "$INSTDIR\english\models\zh\readings.idx"
  Delete "$INSTDIR\english\models\zh\pinyin.txt"
  Delete "$INSTDIR\english\models\zh\tokens.txt"
  Delete "$INSTDIR\english\models\zh\variants.txt"
  Delete "$INSTDIR\english\models\zh\zh_CN-huayan-medium.onnx"
  Delete "$INSTDIR\english\models\zh\asr\model.int8.onnx"
  Delete "$INSTDIR\english\models\zh\asr\tokens.txt"
  RMDir "$INSTDIR\english\models\zh\asr"
  RMDir "$INSTDIR\english\models\zh"
  Delete "$INSTDIR\english\models\en\cmudict.dict"
  Delete "$INSTDIR\english\models\en\LICENSE.cmudict"
  RMDir "$INSTDIR\english\models\en"
  RMDir "$INSTDIR\english\models"
  RMDir "$INSTDIR\english"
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
