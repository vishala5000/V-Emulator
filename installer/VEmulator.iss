#define MyAppName "V Emulator"
#define MyAppVersion "1.0"
#define MyAppPublisher "V Emulator"
[Setup]
AppId={{A7F4C2D1-8B5E-4C3A-9F2D-6E1B0D5A7C99}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppPublisher={#MyAppPublisher}
DefaultDirName={localappdata}\VEmulator
DefaultGroupName={#MyAppName}
DisableProgramGroupPage=yes
PrivilegesRequired=lowest
OutputDir=..\stage
OutputBaseFilename=VEmulator-Setup
SetupIconFile=..\assets\vemulator.ico
UninstallDisplayIcon={app}\VEmulator.exe
Compression=lzma2/ultra64
SolidCompression=yes
WizardStyle=modern
[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"
[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut"; GroupDescription: "Additional icons:"
[Files]
Source: "..\stage\VEmulator-Portable\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs
[Icons]
Name: "{group}\V Emulator"; Filename: "{app}\VEmulator.exe"
Name: "{autodesktop}\V Emulator"; Filename: "{app}\VEmulator.exe"; Tasks: desktopicon
[Run]
Filename: "{app}\VEmulator.exe"; Description: "Launch V Emulator"; Flags: nowait postinstall skipifsilent
