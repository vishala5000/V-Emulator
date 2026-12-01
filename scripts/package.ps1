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
if(-not $exe){
  Write-Host "---- exe files under build dirs ----"
  Get-ChildItem -Path . -Directory -Filter "build*" -ErrorAction SilentlyContinue | ForEach-Object {
    Get-ChildItem $_.FullName -Recurse -File -Filter *.exe -ErrorAction SilentlyContinue |
      ForEach-Object { Write-Host $_.FullName } }
  throw "VEmulator.exe not found after build"
}
Write-Host "Using exe: $exe"
Copy-Item $exe (Join-Path $Stage "VEmulator.exe") -Force
Copy-Item "assets/logo.png","assets/vemulator.ico" (Join-Path $Stage "assets") -Force
Copy-Item "README.md","THIRD_PARTY_NOTICES.md" $Stage -Force
$root=Split-Path $Stage -Parent
$txt = @"
V Emulator - All-in-One ZIP

ONE app: VEmulator.exe (32-bit) - runs on 32-bit AND 64-bit Windows 7 SP1/8/8.1/10/11.

PORTABLE : open VEmulator-Portable and run VEmulator.exe
INSTALL  : run VEmulator-Setup.exe

bin/ contains 3 auto-selected tool profiles (win10 / win8 / win7),
each with its own platform-tools + adb + scrcpy. The app detects Windows
and runs the matching profile, falling back to an older one if needed.
Only your phone USB driver is installed manually.
"@
Set-Content -Path (Join-Path $root "README-FIRST.txt") -Value $txt -Encoding UTF8
Write-Host "Portable ready: $Stage"
