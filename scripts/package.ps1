param([string]$Stage="stage/App")
$ErrorActionPreference="Stop"
New-Item -ItemType Directory -Force -Path $Stage,(Join-Path $Stage "assets") | Out-Null
if(-not (Test-Path "build64/Release/VEmulator.exe")){ throw "x64 exe missing" }
Copy-Item "build64/Release/VEmulator.exe" (Join-Path $Stage "VEmulator.exe") -Force
if(Test-Path "build32/Release/VEmulator.exe"){
  Copy-Item "build32/Release/VEmulator.exe" (Join-Path $Stage "VEmulator-x86.exe") -Force
}
Copy-Item "assets/logo.png","assets/vemulator.ico" (Join-Path $Stage "assets") -Force
Copy-Item "README.md","THIRD_PARTY_NOTICES.md","Run.bat" $Stage -Force
$root=Split-Path $Stage -Parent
New-Item -ItemType Directory -Force -Path $root | Out-Null
$bat = "@echo off`r`nstart `"`" `"%~dp0App\Run.bat`""
Set-Content -Path (Join-Path $root "RUN-PORTABLE.bat") -Value $bat -Encoding ASCII
$txt = @"
V Emulator - All-in-One ZIP

PORTABLE:
  Double-click RUN-PORTABLE.bat here,
  or open App and run Run.bat / VEmulator.exe.

INSTALL:
  Run VEmulator-Setup.exe.
  It installs the same bundled app and tools, creates shortcuts,
  and downloads nothing.

Bundled:
  Full Android platform-tools, scrcpy modern, scrcpy legacy for Windows 7/8,
  x64 and x86 builds. Only your phone USB driver is installed manually.
"@
Set-Content -Path (Join-Path $root "README-FIRST.txt") -Value $txt -Encoding UTF8
Write-Host "Portable folder ready: $Stage"
