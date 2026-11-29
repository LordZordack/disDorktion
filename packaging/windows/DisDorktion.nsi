Unicode true
RequestExecutionLevel admin
Name "DisDorktion"
OutFile "${OUTPUT}"
VIProductVersion "${VERSION}.0"
VIAddVersionKey "ProductName" "DisDorktion"
VIAddVersionKey "FileDescription" "DisDorktion Windows x64 VST3 installer"
VIAddVersionKey "FileVersion" "${VERSION}"
VIAddVersionKey "ProductVersion" "${VERSION}"
VIAddVersionKey "CompanyName" "DisDorktion"
VIAddVersionKey "LegalCopyright" "DisDorktion contributors"

!include "MUI2.nsh"
!include "x64.nsh"
!define UNINSTALL_KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\DisDorktionVST3"

Var Bundle
Var Previous
Var Staging
Var ErrorMessage

!define MUI_WELCOMEPAGE_TEXT "This wizard installs the DisDorktion VST3 for all users. Close your DAW before continuing."
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"

!macro Fail Message
    MessageBox MB_OK|MB_ICONEXCLAMATION "${Message}" /SD IDOK
    SetErrorLevel 2
    Quit
!macroend

!macro SetupPaths
    ${IfNot} ${IsNativeAMD64}
        !insertmacro Fail "DisDorktion requires x64 Windows."
    ${EndIf}
    SetRegView 64
    SetOutPath "$TEMP"
    StrCpy $Bundle "$COMMONFILES64\VST3\DisDorktion.vst3"
    StrCpy $Previous "$Bundle.previous"
    System::Call 'kernel32::CreateMutexW(p 0, i 0, w "Global\DisDorktionVST3Setup") p.r0 ?e'
    Pop $1
    ${If} $0 == 0
    ${OrIf} $1 == 183
        !insertmacro Fail "Close the other DisDorktion installer or uninstaller and try again."
    ${EndIf}
!macroend

!macro CheckUnlocked
    StrCpy $2 "$Bundle\Contents\x86_64-win\DisDorktion.vst3"
    ${If} ${FileExists} "$2"
        ; Request exclusive write access without modifying the file.
        System::Call 'kernel32::CreateFileW(w r2, i 0x40000000, i 0, p 0, i 3, i 0x80, p 0) p.r0'
        ${If} $0 == -1
            ${If} $Staging != ""
                RMDir /r "$Staging"
            ${EndIf}
            !insertmacro Fail "DisDorktion is in use or cannot be opened. Close any DAW using it, then try again."
        ${EndIf}
        System::Call 'kernel32::CloseHandle(p r0)'
    ${EndIf}
!macroend

!macro RecoverPrevious
    ${If} ${FileExists} "$Previous\*.*"
        ClearErrors
        ${If} ${FileExists} "$Bundle\*.*"
            RMDir /r "$Previous"
        ${Else}
            Rename "$Previous" "$Bundle"
        ${EndIf}
        ${If} ${Errors}
            !insertmacro Fail "The previous DisDorktion setup could not be recovered. Close your DAW and try again."
        ${EndIf}
    ${EndIf}
!macroend

Function .onInit
    !insertmacro SetupPaths
FunctionEnd

Function un.onInit
    !insertmacro SetupPaths
FunctionEnd

Section "Install DisDorktion"
    !insertmacro RecoverPrevious
    StrCpy $ErrorMessage "Setup could not stage the new VST3. Check available disk space and permissions."
    ClearErrors
    CreateDirectory "$COMMONFILES64\VST3"
    IfErrors failed
    GetTempFileName $Staging "$COMMONFILES64\VST3"
    IfErrors failed
    Delete "$Staging"
    IfErrors failed
    SetOutPath "$Staging"
    IfErrors failed
    File /r "${PAYLOAD}\*.*"
    IfErrors failed
    WriteUninstaller "$Staging\Uninstall.exe"
    IfErrors failed
    SetOutPath "$TEMP"

    !insertmacro CheckUnlocked
    StrCpy $ErrorMessage "Setup could not replace the VST3. Close any DAW using DisDorktion and try again."
    ${If} ${FileExists} "$Bundle\*.*"
        ClearErrors
        Rename "$Bundle" "$Previous"
        IfErrors failed
    ${EndIf}
    ClearErrors
    Rename "$Staging" "$Bundle"
    IfErrors rollback
    StrCpy $Staging ""

    ClearErrors
    WriteRegStr HKLM "${UNINSTALL_KEY}" "DisplayName" "DisDorktion (VST3)"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "DisplayVersion" "${VERSION}"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "Publisher" "DisDorktion"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "InstallLocation" "$Bundle"
    WriteRegStr HKLM "${UNINSTALL_KEY}" "UninstallString" '$\"$Bundle\Uninstall.exe$\"'
    WriteRegDWORD HKLM "${UNINSTALL_KEY}" "NoModify" 1
    WriteRegDWORD HKLM "${UNINSTALL_KEY}" "NoRepair" 1
    ${If} ${Errors}
        !insertmacro Fail "The VST3 was installed, but Windows could not register it for removal. Run setup again."
    ${EndIf}
    RMDir /r "$Previous"
    Goto done

rollback:
    ${If} ${FileExists} "$Previous\*.*"
        ClearErrors
        Rename "$Previous" "$Bundle"
        ${If} ${Errors}
            StrCpy $ErrorMessage "Setup could not restore the old bundle. It is preserved at $Previous."
        ${EndIf}
    ${EndIf}
failed:
    SetOutPath "$TEMP"
    ${If} $Staging != ""
        RMDir /r "$Staging"
        Delete "$Staging"
    ${EndIf}
    !insertmacro Fail "$ErrorMessage"
done:
SectionEnd

Section "Uninstall"
    !insertmacro RecoverPrevious
    !insertmacro CheckUnlocked
    ClearErrors
    Delete "$Bundle\Contents\x86_64-win\DisDorktion.vst3"
    ${If} ${Errors}
        !insertmacro Fail "Windows could not remove DisDorktion. Close your DAW and try again."
    ${EndIf}
    RMDir /r "$Bundle"
    ${If} ${Errors}
        !insertmacro Fail "Windows could not remove all DisDorktion files. Close your DAW and try again."
    ${EndIf}
    DeleteRegKey HKLM "${UNINSTALL_KEY}"
SectionEnd
