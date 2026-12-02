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
           'echo == Starting scrcpy (Normal) ==',
           'scrcpy.exe',
           'echo.',
           'pause')
  Set-Content -Path (Join-Path $Stage ("Test-Mirror-" + $prof + ".bat")) -Value $lines -Encoding ASCII

  $safe=@('@echo off',
           ('cd /d "%~dp0bin\' + $prof + '"'),
           'echo == ADB devices ==',
           'adb.exe devices -l',
           'echo.',
           'echo == Starting scrcpy (SAFE MODE - Software Rendering) ==',
           'scrcpy.exe --render-driver=software --max-size=1024 --no-audio',
           'echo.',
           'pause')
  Set-Content -Path (Join-Path $Stage ("Test-Mirror-" + $prof + "-Safe.bat")) -Value $safe -Encoding ASCII
}

$root=Split-Path $Stage -Parent
$txt = @"
V Emulator - All-in-One ZIP

If the normal Test-Mirror bat closes immediately with "Killing the server":
  1. Run Test-Mirror-win10-Safe.bat (or win7-Safe)
  2. If the phone screen appears, open V Emulator
  3. Go to Play panel and check "Safe mode (fixes GPU crash)"
  4. Press Start mirror
"@
Set-Content -Path (Join-Path $root "README-FIRST.txt") -Value $txt -Encoding UTF8
Write-Host "Portable ready: $Stage"
