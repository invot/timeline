; Inno Setup 6 script for timeline.
;
; Built by .github/workflows/windows.yml, which stages the compiled binaries in
; dist/stage before invoking ISCC. Relative paths below resolve from this file's
; directory, so the script assumes that layout:
;
;   dist/stage/Standalone/timeline.exe
;   dist/stage/VST3/timeline.vst3/...
;
; The version can be overridden with /DMyAppVersion=1.2.3.

#ifndef MyAppVersion
  #define MyAppVersion "1.0.0"
#endif

#define MyAppName "timeline"
#define MyAppPublisher "Cdbx"
#define MyAppUrl "https://github.com/invot/timeline"
#define MyAppExeName "timeline.exe"
#define StageDir "..\dist\stage"

[Setup]
AppId={{8F3B1C42-5A6E-4C1D-9B57-2E4A7C1D6F80}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppVerName={#MyAppName} {#MyAppVersion}
AppPublisher={#MyAppPublisher}
AppPublisherURL={#MyAppUrl}
AppSupportURL={#MyAppUrl}
AppUpdatesURL={#MyAppUrl}
DefaultDirName={autopf}\{#MyAppPublisher}\{#MyAppName}
DefaultGroupName={#MyAppName}
DisableProgramGroupPage=yes
UninstallDisplayIcon={app}\{#MyAppExeName}
SetupIconFile=..\Source\platform\app.ico
OutputDir=..\dist
OutputBaseFilename=timeline-{#MyAppVersion}-windows-x64-setup
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
CloseApplications=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
VersionInfoDescription={#MyAppName} {#MyAppVersion} setup
VersionInfoProductName={#MyAppName}
VersionInfoCompany={#MyAppPublisher}
VersionInfoVersion={#MyAppVersion}

[Types]
Name: "full"; Description: "Standalone app and VST3 plugin"
Name: "custom"; Description: "Custom"; Flags: iscustom

[Components]
Name: "standalone"; Description: "Standalone application"; Types: full
Name: "vst3"; Description: "VST3 plugin (64-bit, installed for all users)"; Types: full

[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut"; GroupDescription: "Additional shortcuts:"; Components: standalone

[Files]
Source: "{#StageDir}\Standalone\{#MyAppExeName}"; DestDir: "{app}"; Components: standalone; Flags: ignoreversion
Source: "{#StageDir}\VST3\timeline.vst3\*"; DestDir: "{commoncf64}\VST3\timeline.vst3"; Components: vst3; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; Components: standalone
Name: "{autodesktop}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; Components: standalone; Tasks: desktopicon

[Run]
Filename: "{app}\{#MyAppExeName}"; Description: "Launch {#MyAppName}"; Flags: nowait postinstall skipifsilent
