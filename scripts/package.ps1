param([string]$Stage="stage/VEmulator-Portable")
$ErrorActionPreference="Stop"
New-Item -ItemType Directory -Force -Path $Stage,(Join-Path $Stage "assets") | Out-Null
$cands=@("build32/out/VEmulator.exe","build32/Release/VEmulator.exe","build32/VEmulator.exe",
         "build/out/VEmulator.exe","build/Release/VEmulator.exe","build/VEmulator.exe")
$exe=$null
foreach($c in $cands){ if(Test-Path $c){ $exe=(Resolve-Path $c).Path; break } }
if(-not $exe){
  $hits=@(Get-ChildItem -Path . -Recurse -Filter VEmulator.exe -File -ErrorAction SilentlyContinue |
          Where-Object { $_.FullName -notmatch '\\(stage|_tools|\.git)\\' })
  foreach($h in $hits){ Write-Host "found: $($h.FullName)" }
  if($hits.Count -gt 0){ $exe=$hits[0].FullName }
}
if(-not $exe){ throw "VEmulator.exe not found after build" }
Write-Host "Using exe: $exe"
Copy-Item $exe (Join-Path $Stage "VEmulator.exe") -Force
Copy-Item "assets/logo.png","assets/vemulator.ico" (Join-Path $Stage "assets") -Force
Copy-Item "README.md","THIRD_PARTY_NOTICES.md" $Stage -Force
foreach($prof in @("win10","win8","win7")){
  $lines=@('@echo off',
           ('cd /d "%~dp0bin\' + $prof + '"'),
           'echo == ADB devices ==',
           'adb.exe devices -l',
           'echo.',
           'echo == Starting scrcpy ==',
           'scrcpy.exe',
           'echo.',
           'pause')
  Set-Content -Path (Join-Path $Stage ("Test-Mirror-" + $prof + ".bat")) -Value $lines -Encoding ASCII
}
$root=Split-Path $Stage -Parent
$txt = @"
V Emulator - All-in-One ZIP

PORTABLE : open VEmulator-Portable and run VEmulator.exe
INSTALL  : run VEmulator-Setup.exe

If Play panel stays blank:
  1. Open VEmulator-Portable
  2. Run Test-Mirror-win10.bat / win8 / win7 matching your Windows
  3. If scrcpy shows the phone there, press Dock/Overlay inside V Emulator
  4. If scrcpy shows an error, that error is the actual cause

Profiles in bin/ are auto-selected by Windows version.
"@
Set-Content -Path (Join-Path $root "README-FIRST.txt") -Value $txt -Encoding UTF8
Write-Host "Portable ready: $Stage"
