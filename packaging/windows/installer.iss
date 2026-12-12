; Inno Setup 6 script for EntroTransfer. Run packaging\windows\build.ps1 first.
#define AppName "EntroTransfer"
#define AppVersion "0.1.0"
#define AppPublisher "Entrogic"

[Setup]
AppId={{6B1E2B5E-3C0A-4E57-9F0B-0E7A51C7E3A1}
AppName={#AppName}
AppVersion={#AppVersion}
AppPublisher={#AppPublisher}
DefaultDirName={autopf}\{#AppPublisher}\{#AppName}
DefaultGroupName={#AppName}
UninstallDisplayIcon={app}\EntroTransfer.exe
SetupIconFile=..\..\assets\branding\app-icon.ico
OutputDir=..\..\dist
OutputBaseFilename=EntroTransfer-{#AppVersion}-Setup
Compression=lzma2
SolidCompression=yes
ArchitecturesInstallIn64BitMode=x64compatible
WizardStyle=modern
PrivilegesRequiredOverridesAllowed=dialog

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; Flags: unchecked

[Files]
Source: "..\..\dist\EntroTransfer\*"; DestDir: "{app}"; Flags: recursesubdirs ignoreversion

[Icons]
Name: "{group}\{#AppName}"; Filename: "{app}\EntroTransfer.exe"
Name: "{autodesktop}\{#AppName}"; Filename: "{app}\EntroTransfer.exe"; Tasks: desktopicon

[Run]
Filename: "{app}\EntroTransfer.exe"; Description: "{cm:LaunchProgram,{#AppName}}"; Flags: nowait postinstall skipifsilent
