; Inno Setup 6 script for VoxAP (Windows, 64-bit).
; After a Release build:   iscc installer\windows\VoxAP.iss
; Output:                   dist\VoxAP-1.1.0-Windows-Setup.exe

#define AppName      "VoxAP"
#define AppVersion   "1.1.0"
#define AppPublisher "Humble Bexar Audio"
#define Artefacts    "..\..\build\VoxAP_artefacts\Release"

[Setup]
AppId={{AB10EBA7-E678-4BEB-AC7E-6F2C1B9F3A2D}
AppName={#AppName}
AppVersion={#AppVersion}
AppVerName={#AppName} {#AppVersion}
AppPublisher={#AppPublisher}
DefaultDirName={commonpf64}\{#AppPublisher}\{#AppName}
DefaultGroupName={#AppPublisher}\{#AppName}
DisableProgramGroupPage=yes
OutputDir=..\..\dist
OutputBaseFilename={#AppName}-{#AppVersion}-Windows-Setup
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0
PrivilegesRequired=admin
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
InfoBeforeFile=before.txt
InfoAfterFile=after.txt
UninstallDisplayName={#AppName} {#AppVersion}
UninstallDisplayIcon={app}\{#AppName}.exe

[Types]
Name: "full";   Description: "Full installation"
Name: "custom"; Description: "Custom installation"; Flags: iscustom

[Components]
Name: "vst3";  Description: "VST3 plug-in (Ableton Live, Cubase, Studio One, Reaper, FL Studio, Bitwig…)"; Types: full custom
Name: "app";   Description: "Standalone app";       Types: full
Name: "guide"; Description: "User guide (PDF)";     Types: full custom

[Files]
Source: "{#Artefacts}\VST3\{#AppName}.vst3\*"; DestDir: "{commoncf64}\VST3\{#AppName}.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs; Components: vst3
Source: "{#Artefacts}\Standalone\{#AppName}.exe"; DestDir: "{app}"; Flags: ignoreversion; Components: app
Source: "..\..\docs\{#AppName} User Guide.pdf"; DestDir: "{app}"; Flags: ignoreversion; Components: guide

[Icons]
Name: "{group}\{#AppName}";            Filename: "{app}\{#AppName}.exe";            Components: app
Name: "{group}\{#AppName} User Guide"; Filename: "{app}\{#AppName} User Guide.pdf"; Components: guide
Name: "{group}\Uninstall {#AppName}";  Filename: "{uninstallexe}"

[Run]
Filename: "{app}\{#AppName} User Guide.pdf"; Description: "Open the user guide"; Flags: postinstall shellexec skipifsilent unchecked; Components: guide
