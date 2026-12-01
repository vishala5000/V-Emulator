param([string]$Stage="stage/VEmulator-Portable")
$ErrorActionPreference="Stop"
New-Item -ItemType Directory -Force -Path $Stage,(Join-Path $Stage "assets") | Out-Null
$cands=@("build32/Release/VEmulator.exe","build32/VEmulator.exe","build/Release/VEmulator.exe","build/VEmulator.exe")
$exe=$null
foreach($c in $cands){ if(Test-Path $c){ $exe=$c; break } }
if(-not $exe){
  $f=Get-ChildItem -Path . -Recurse -Filter VEmulator.exe -ErrorAction SilentlyContinue |
     Where-Object { $_.FullName -notlike "*\stage\*" } | Select-Object -First 1
  if($f){ $exe=$f.FullName }
}
if(-not $exe){ throw "VEmulator.exe not found after build" }
Write-Host "Using exe: $exe"
Copy-Item $exe (Join-Path $Stage "VEmulator.exe") -Force
Copy-Item "assets/logo.png","assets/vemulator.ico" (Join-Path $Stage "assets") -Force
Copy-Item "README.md","THIRD_PARTY_NOTICES.md" $Stage -Force
$root=Split-Path $Stage -Parent
$txt = @"
V Emulator - All-in-One ZIP

ONE app: VEmulator.exe (32-bit). Runs on 32-bit AND 64-bit Windows 7/8/8.1/10/11.

PORTABLE : open VEmulator-Portable and run VEmulator.exe
INSTALL  : run VEmulator-Setup.exe (same app, shortcuts, no downloads)

Bundled in bin/: 32-bit adb + scrcpy, legacy scrcpy for old Windows,
and the full Android platform-tools folder.
Only your phone USB driver is installed manually.
"@
Set-Content -Path (Join-Path $root "README-FIRST.txt") -Value $txt -Encoding UTF8
Write-Host "Portable ready: $Stage"
