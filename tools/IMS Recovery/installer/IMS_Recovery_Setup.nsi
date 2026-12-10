; ============================================================
; IMS Recovery - installer script (NSIS 3)
; For the owner / administrator computer only.
; ============================================================

Unicode True
ManifestDPIAware True
SetCompressor /SOLID lzma

!include "MUI2.nsh"
!include "LogicLib.nsh"
!include "x64.nsh"
!include "FileFunc.nsh"

; ---------- change these if your files move ----------
!define SRC    "C:\Users\arsh2\OneDrive\Desktop\installer"
!define APPDIR "${SRC}\IMS_Recovery"

!define PRODUCT_NAME      "IMS Recovery"
!define PRODUCT_VERSION   "1.0.0"
!define PRODUCT_PUBLISHER "arshc0der"
!define PRODUCT_WEB_SITE  "https://github.com/arshc0der/Inventory-Management-System"
!define PRODUCT_EXE       "IMSRecovery.exe"
!define PRODUCT_UNINST_KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\${PRODUCT_NAME}"
!define PRODUCT_APPPATH_KEY "Software\Microsoft\Windows\CurrentVersion\App Paths\${PRODUCT_EXE}"

; ---------- stop the build if the app folder is incomplete ----------
!if ! /FileExists "${APPDIR}\${PRODUCT_EXE}"
  !error "IMSRecovery.exe is missing from ${APPDIR}"
!endif
!if ! /FileExists "${APPDIR}\Qt6Core.dll"
  !error "Qt DLLs are missing. Run windeployqt on IMSRecovery.exe first."
!endif
!if ! /FileExists "${APPDIR}\platforms\qwindows.dll"
  !error "platforms\qwindows.dll is missing. Run windeployqt first."
!endif
!if ! /FileExists "${APPDIR}\sqldrivers\qsqlite.dll"
  !error "sqldrivers\qsqlite.dll is missing. The app cannot open the database without it."
!endif
!if ! /FileExists "${APPDIR}\multimedia\*.dll"
  !warning "No multimedia plugin found: the camera photo will not work."
!endif

Name "${PRODUCT_NAME} ${PRODUCT_VERSION}"
OutFile "IMS_Recovery_Tool_WIN.exe"
InstallDir "$PROGRAMFILES64\${PRODUCT_NAME}"
RequestExecutionLevel admin
ShowInstDetails show
ShowUnInstDetails show
BrandingText "IMS - free and open source (MIT)"

VIProductVersion "${PRODUCT_VERSION}.0"
VIFileVersion    "${PRODUCT_VERSION}.0"

; ---------- look ----------
!define MUI_ABORTWARNING
!define MUI_ICON   "${SRC}\logo.ico"
!define MUI_UNICON "${SRC}\logo.ico"
!define MUI_WELCOMEFINISHPAGE_BITMAP   "${SRC}\setup.bmp"
!define MUI_UNWELCOMEFINISHPAGE_BITMAP "${SRC}\setup.bmp"
!define MUI_HEADERIMAGE
!define MUI_HEADERIMAGE_RIGHT
!define MUI_HEADERIMAGE_BITMAP   "${SRC}\header.bmp"
!define MUI_HEADERIMAGE_UNBITMAP "${SRC}\header.bmp"

!define MUI_WELCOMEPAGE_TEXT "This will install ${PRODUCT_NAME} ${PRODUCT_VERSION}.$\r$\n$\r$\nIt is a last-resort tool for the owner or administrator. Do not install it on employee computers.$\r$\n$\r$\nClose IMS before you continue."
!define MUI_LICENSEPAGE_CHECKBOX

; Start the app as the normal user, so Windows still shows its administrator prompt.
!define MUI_FINISHPAGE_RUN
!define MUI_FINISHPAGE_RUN_TEXT "Run ${PRODUCT_NAME}"
!define MUI_FINISHPAGE_RUN_FUNCTION LaunchAsUser
!define MUI_FINISHPAGE_RUN_NOTCHECKED
!define MUI_FINISHPAGE_LINK "Visit our website"
!define MUI_FINISHPAGE_LINK_LOCATION "${PRODUCT_WEB_SITE}"

!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_LICENSE "${SRC}\DISCLAIMER.txt"
!insertmacro MUI_PAGE_COMPONENTS
!define MUI_PAGE_CUSTOMFUNCTION_LEAVE FixInstallDir
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH

!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES

!insertmacro MUI_LANGUAGE "English"

VIAddVersionKey /LANG=${LANG_ENGLISH} "ProductName"      "${PRODUCT_NAME}"
VIAddVersionKey /LANG=${LANG_ENGLISH} "ProductVersion"   "${PRODUCT_VERSION}"
VIAddVersionKey /LANG=${LANG_ENGLISH} "FileVersion"      "${PRODUCT_VERSION}"
VIAddVersionKey /LANG=${LANG_ENGLISH} "FileDescription"  "${PRODUCT_NAME} Setup"
VIAddVersionKey /LANG=${LANG_ENGLISH} "CompanyName"      "${PRODUCT_PUBLISHER}"
VIAddVersionKey /LANG=${LANG_ENGLISH} "LegalCopyright"   "${PRODUCT_PUBLISHER} - MIT License"
VIAddVersionKey /LANG=${LANG_ENGLISH} "OriginalFilename" "IMS_Recovery_Tool_WIN.exe"

; ---------- helpers ----------
!macro CheckNotRunning UN
Function ${UN}CheckNotRunning
  retry:
  IfFileExists "$INSTDIR\${PRODUCT_EXE}" 0 done
  ClearErrors
  FileOpen $0 "$INSTDIR\${PRODUCT_EXE}" a
  IfErrors 0 opened
    MessageBox MB_RETRYCANCEL|MB_ICONEXCLAMATION "${PRODUCT_NAME} is running. Close it, then click Retry." /SD IDCANCEL IDRETRY retry
    Abort
  opened:
  FileClose $0
  done:
FunctionEnd
!macroend
!insertmacro CheckNotRunning ""
!insertmacro CheckNotRunning "un."

; Always install into a folder of its own, because uninstalling removes that folder.
Function FixInstallDir
  ${GetFileName} "$INSTDIR" $0
  ${If} $0 != "${PRODUCT_NAME}"
    StrCpy $INSTDIR "$INSTDIR\${PRODUCT_NAME}"
  ${EndIf}
FunctionEnd

Function LaunchAsUser
  Exec '"$WINDIR\explorer.exe" "$INSTDIR\${PRODUCT_EXE}"'
FunctionEnd

Function .onInit
  ${IfNot} ${RunningX64}
    MessageBox MB_ICONSTOP "${PRODUCT_NAME} needs 64-bit Windows." /SD IDOK
    Abort
  ${EndIf}
  SetRegView 64
  SetShellVarContext all

  ; Reuse the folder of an earlier installation.
  ${If} $INSTDIR == "$PROGRAMFILES64\${PRODUCT_NAME}"
    ReadRegStr $0 HKLM "${PRODUCT_UNINST_KEY}" "InstallLocation"
    ${If} $0 != ""
      StrCpy $INSTDIR $0
    ${EndIf}
  ${EndIf}
  Call FixInstallDir
FunctionEnd

; ---------- install ----------
Section "${PRODUCT_NAME} (required)" SecMain
  SectionIn RO
  Call CheckNotRunning

  SetOutPath "$INSTDIR"
  SetOverwrite on
  ; Never ship databases, backups, scripts or build leftovers.
  File /r /x "*.db" /x "*.db-wal" /x "*.db-shm" /x "*.recovery-backup-*" /x "*.py" /x "*.o" /x "*.obj" /x "*.cpp" /x "*.h" /x "*.pro" /x "Makefile*" "${APPDIR}\*.*"
  File "${SRC}\DISCLAIMER.txt"
  WriteUninstaller "$INSTDIR\uninst.exe"

  WriteIniStr "$INSTDIR\${PRODUCT_NAME}.url" "InternetShortcut" "URL" "${PRODUCT_WEB_SITE}"
  CreateDirectory "$SMPROGRAMS\${PRODUCT_NAME}"
  CreateShortCut "$SMPROGRAMS\${PRODUCT_NAME}\${PRODUCT_NAME}.lnk" "$INSTDIR\${PRODUCT_EXE}"
  CreateShortCut "$SMPROGRAMS\${PRODUCT_NAME}\Website.lnk" "$INSTDIR\${PRODUCT_NAME}.url"
  CreateShortCut "$SMPROGRAMS\${PRODUCT_NAME}\Uninstall.lnk" "$INSTDIR\uninst.exe"

  WriteRegStr HKLM "${PRODUCT_APPPATH_KEY}" "" "$INSTDIR\${PRODUCT_EXE}"
  WriteRegStr HKLM "${PRODUCT_UNINST_KEY}" "DisplayName"     "${PRODUCT_NAME}"
  WriteRegStr HKLM "${PRODUCT_UNINST_KEY}" "DisplayVersion"  "${PRODUCT_VERSION}"
  WriteRegStr HKLM "${PRODUCT_UNINST_KEY}" "DisplayIcon"     "$INSTDIR\${PRODUCT_EXE}"
  WriteRegStr HKLM "${PRODUCT_UNINST_KEY}" "Publisher"       "${PRODUCT_PUBLISHER}"
  WriteRegStr HKLM "${PRODUCT_UNINST_KEY}" "URLInfoAbout"    "${PRODUCT_WEB_SITE}"
  WriteRegStr HKLM "${PRODUCT_UNINST_KEY}" "InstallLocation" "$INSTDIR"
  WriteRegStr HKLM "${PRODUCT_UNINST_KEY}" "UninstallString" '"$INSTDIR\uninst.exe"'
  WriteRegStr HKLM "${PRODUCT_UNINST_KEY}" "QuietUninstallString" '"$INSTDIR\uninst.exe" /S'
  WriteRegDWORD HKLM "${PRODUCT_UNINST_KEY}" "NoModify" 1
  WriteRegDWORD HKLM "${PRODUCT_UNINST_KEY}" "NoRepair" 1
  ${GetSize} "$INSTDIR" "/S=0K" $0 $1 $2
  IntFmt $0 "0x%08X" $0
  WriteRegDWORD HKLM "${PRODUCT_UNINST_KEY}" "EstimatedSize" "$0"
SectionEnd

Section /o "Desktop shortcut" SecDesktop
  CreateShortCut "$DESKTOP\${PRODUCT_NAME}.lnk" "$INSTDIR\${PRODUCT_EXE}"
SectionEnd

!insertmacro MUI_FUNCTION_DESCRIPTION_BEGIN
  !insertmacro MUI_DESCRIPTION_TEXT ${SecMain} "The recovery tool and its Start menu entry."
  !insertmacro MUI_DESCRIPTION_TEXT ${SecDesktop} "Adds an icon to the desktop. Not needed for a rarely used tool."
!insertmacro MUI_FUNCTION_DESCRIPTION_END

; ---------- uninstall ----------
Function un.onInit
  SetRegView 64
  SetShellVarContext all
  ; Refuse to delete a folder that is not ours.
  IfFileExists "$INSTDIR\${PRODUCT_EXE}" +3
    MessageBox MB_ICONSTOP "${PRODUCT_NAME} was not found in $INSTDIR. Nothing was removed." /SD IDOK
    Abort
FunctionEnd

Section "Uninstall"
  Call un.CheckNotRunning

  Delete "$DESKTOP\${PRODUCT_NAME}.lnk"
  RMDir /r "$SMPROGRAMS\${PRODUCT_NAME}"
  RMDir /r "$INSTDIR"

  DeleteRegKey HKLM "${PRODUCT_UNINST_KEY}"
  DeleteRegKey HKLM "${PRODUCT_APPPATH_KEY}"

  DetailPrint "Backups, photos and logs were kept. Delete them yourself if you no longer need them."
SectionEnd
