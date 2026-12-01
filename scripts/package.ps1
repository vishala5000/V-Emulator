param([string]$Stage="stage/VEmulator-Portable")
$ErrorActionPreference="Stop"
New-Item -ItemType Directory -Force -Path $Stage,(Join-Path $Stage "assets") | Out-Null
if(-not (Test-Path "build32/Release/VEmulator.exe")){ throw "universal exe missing" }
Copy-Item "build32/Release/VEmulator.exe" (Join-Path $Stage "VEmulator.exe") -Force
Copy-Item "assets/logo.png","assets/vemulator.ico" (Join-Path $Stage "assets") -Force
Copy-Item "README.md","THIRD_PARTY_NOTICES.md" $Stage -Force
$root=Split-Path $Stage -Parent
$txt = @"
V Emulator - All-in-One ZIP

ONE app: VEmulator.exe (32-bit). It runs on 32-bit AND 64-bit Windows 7/8/8.1/10/11.

PORTABLE:
  Open VEmulator-Portable and run VEmulator.exe.

INSTALL:
  Run VEmulator-Setup.exe. It installs the same single app and bundled tools,
  creates shortcuts, and downloads nothing.

Bundled inside bin/:
  32-bit adb + scrcpy (works on 32/64-bit Windows), scrcpy legacy for old Windows,
  and the full Android platform-tools folder.
Only your phone USB driver is installed manually.
"@
Set-Content -Path (Join-Path $root "README-FIRST.txt") -Value $txt -Encoding UTF8
Write-Host "Portable ready: $Stage"
