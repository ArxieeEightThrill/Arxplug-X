#define MyAppName "arxplug-X"
#define MyAppVersion "1.0.0"
#define MyAppPublisher "Arsii"
#define MyAppURL "https://github.com/ArxieeEightThrill/Arxplug-X"
#define MyAppExeName "arxplug-X.exe"

[Setup]
AppId={{8E9A7B2C-4F1D-4C3A-9B5E-2A7D6C8E1F04}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppPublisher={#MyAppPublisher}
AppPublisherURL={#MyAppURL}
AppSupportURL={#MyAppURL}
AppUpdatesURL={#MyAppURL}
DefaultDirName={autopf}\{#MyAppName}
DefaultGroupName={#MyAppName}
AllowNoIcons=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
OutputDir=..\dist
OutputBaseFilename=arxplug-X-Setup
Compression=lzma2
SolidCompression=yes
WizardStyle=modern

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Types]
Name: "full"; Description: "Instal Lengkap (Standalone + VST3)"
Name: "standalone"; Description: "Hanya Standalone (.exe)"
Name: "vst3"; Description: "Hanya VST3 Plugin (untuk DAW)"
Name: "custom"; Description: "Kustom"; Flags: iscustom

[Components]
Name: "standalone"; Description: "Aplikasi Standalone (arxplug-X.exe)"; Types: full standalone custom
Name: "vst3"; Description: "Plugin VST3 (C:\Program Files\Common Files\VST3\arxplug-X.vst3)"; Types: full vst3 custom

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Components: standalone; Flags: unchecked

[Files]
Source: "..\build\arxplug_X_artefacts\Release\Standalone\arxplug-X.exe"; DestDir: "{app}"; Components: standalone; Flags: ignoreversion
Source: "..\build\arxplug_X_artefacts\Release\VST3\arxplug-X.vst3\*"; DestDir: "{commoncf64}\VST3\arxplug-X.vst3"; Components: vst3; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "..\themes\*.arx"; DestDir: "{app}\themes"; Flags: ignoreversion
Source: "..\docs\ARX_FORMAT.md"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{group}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; Components: standalone
Name: "{group}\{cm:UninstallProgram,{#MyAppName}}"; Filename: "{uninstallexe}"
Name: "{autodesktop}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; Tasks: desktopicon; Components: standalone

[Run]
Filename: "{app}\{#MyAppExeName}"; Description: "{cm:LaunchProgram,{#StringChange(MyAppName, '&', '&&')}}"; Flags: nowait postinstall skipifsilent; Components: standalone
