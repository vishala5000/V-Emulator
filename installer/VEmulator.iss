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
Source: "..\stage\App\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs
[Icons]
Name: "{group}\V Emulator"; Filename: "{app}\VEmulator.exe"; Check: Is64
Name: "{group}\V Emulator (32-bit)"; Filename: "{app}\VEmulator-x86.exe"; Check: Is32
Name: "{autodesktop}\V Emulator"; Filename: "{app}\VEmulator.exe"; Tasks: desktopicon; Check: Is64
Name: "{autodesktop}\V Emulator"; Filename: "{app}\VEmulator-x86.exe"; Tasks: desktopicon; Check: Is32
[Run]
Filename: "{app}\VEmulator.exe"; Description: "Launch V Emulator"; Flags: nowait postinstall skipifsilent; Check: Is64
Filename: "{app}\VEmulator-x86.exe"; Description: "Launch V Emulator"; Flags: nowait postinstall skipifsilent; Check: Is32
[Code]
function Is64: Boolean;
begin
  Result := IsWin64;
end;
function Is32: Boolean;
begin
  Result := not IsWin64;
end;
