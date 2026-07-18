;==============================================================================
;  aPathetic FX — Inno Setup script
;
;  Packages the Release standalone app + VST3 for distribution.
;
;  Prerequisites:
;    1. Build Release | x64 in Visual Studio (Shared Code, Standalone, VST3)
;    2. Install Inno Setup 6: https://jrsoftware.org/isinfo.php
;
;  Compile:
;    - Run:  .\build-installer.ps1
;    - Or open this file in Inno Setup Compiler and press Ctrl+F9
;    - Or:   ISCC.exe aPatheticFX.iss
;
;  Output:
;    Installer\Output\aPatheticFX-Setup-1.0.0.exe
;==============================================================================

#define MyAppName      "aPathetic FX"
#define MyAppVersion   "1.0.0"
#define MyAppPublisher "aPathetic2"
#define MyAppURL       "https://github.com/aPathetic2/aPathetic-FX"
#define MyAppExeName   "aPathetic FX.exe"

; Release build outputs (relative to this .iss file)
#define BuildRoot      "..\Builds\VisualStudio2026\x64\Release"
#define StandaloneSrc  BuildRoot + "\Standalone Plugin\" + MyAppExeName
#define Vst3Src        BuildRoot + "\VST3\aPathetic FX.vst3\*"

[Setup]
; Unique product ID — keep stable across versions so upgrades replace the old install
AppId={{B8F3D1A2-6E4C-4B9D-8A12-7C6E3F9A5B81}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppVerName={#MyAppName} {#MyAppVersion}
AppPublisher={#MyAppPublisher}
AppPublisherURL={#MyAppURL}
AppSupportURL={#MyAppURL}
DefaultDirName={autopf}\{#MyAppName}
DefaultGroupName={#MyAppName}
DisableProgramGroupPage=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
OutputDir=Output
OutputBaseFilename=aPatheticFX-Setup-{#MyAppVersion}
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern
SetupIconFile=assets\apathetic-fx-icon.ico
UninstallDisplayIcon={app}\apathetic-fx-icon.ico
UsePreviousAppDir=yes
DisableDirPage=no
CloseApplications=yes
RestartApplications=no

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; \
    GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked
Name: "startmenu"; Description: "Create Start Menu shortcuts"; \
    GroupDescription: "{cm:AdditionalIcons}"; Flags: checkedonce

[Files]
Source: "{#StandaloneSrc}"; DestDir: "{app}"; Flags: ignoreversion
Source: "assets\apathetic-fx-icon.ico"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#Vst3Src}"; DestDir: "{commoncf64}\VST3\aPathetic FX.vst3"; \
    Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; \
    IconFilename: "{app}\apathetic-fx-icon.ico"; Tasks: startmenu
Name: "{autodesktop}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; \
    IconFilename: "{app}\apathetic-fx-icon.ico"; Tasks: desktopicon

[Run]
Filename: "{app}\{#MyAppExeName}"; Description: "{cm:LaunchProgram,{#StringChange(MyAppName, '&', '&&')}}"; \
    Flags: nowait postinstall skipifsilent
