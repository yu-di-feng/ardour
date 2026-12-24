; Inno Setup script for Ardour 9 Windows x64 installer
;
; Prerequisite: a complete portable install tree (waf install output plus
; runtime DLLs) and the ChineseSimplified.isl language file.
;
; Layout expected (paths relative to this script):
;   ..\..\..\..\ardour-win64\      portable install tree (bin/, lib/, share/)
;   ..\..\..\..\dist\              output directory for the setup .exe
;   ..\..\..\..\ChineseSimplified.isl
;
; Adjust the three WorkspaceRoot defines if your tree differs.

#define WorkspaceRoot "..\..\.."
#define AppVersion "9.11.197"
#define MainExe "lib\ardour9\ardour-9.11.197.exe"

[Setup]
AppId={{8F7A2C9B-1D4E-4A6B-9C3D-2E5F1A7B8C9D}
AppName=Ardour 9
AppVersion={#AppVersion}
AppVerName=Ardour {#AppVersion}
VersionInfoVersion={#AppVersion}
DefaultDirName={autopf}\Ardour9
DefaultGroupName=Ardour 9
UninstallDisplayName=Ardour 9
UninstallDisplayIcon={app}\{#MainExe}
SetupIconFile={#WorkspaceRoot}\ardour\gtk2_ardour\icons\Ardour.ico
OutputDir={#WorkspaceRoot}\dist
OutputBaseFilename=Ardour9-{#AppVersion}-Windows-x64-Setup
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern
ArchitecturesAllowed=x64compatible
PrivilegesRequired=admin
ChangesEnvironment=no

[Languages]
Name: "chinesesimplified"; MessagesFile: "{#WorkspaceRoot}\ChineseSimplified.isl"
Name: "english"; MessagesFile: "compiler:Default.isl"

[Files]
Source: "{#WorkspaceRoot}\ardour-win64\*"; DestDir: "{app}"; Flags: recursesubdirs createallsubdirs ignoreversion

[Icons]
Name: "{group}\Ardour 9"; Filename: "{app}\{#MainExe}"; IconFilename: "{app}\{#MainExe}"
Name: "{commondesktop}\Ardour 9"; Filename: "{app}\{#MainExe}"; IconFilename: "{app}\{#MainExe}"

[Run]
Filename: "{app}\{#MainExe}"; Description: "{cm:LaunchProgram,Ardour 9}"; Flags: nowait postinstall skipifsilent


