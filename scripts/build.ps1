param([string]$BuildDir="build32",[string]$Arch="x86")
$ErrorActionPreference="Stop"
function Find-VsWhere {
  $p="${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
  if(Test-Path $p){ return $p }
  $p="${env:ProgramFiles}\Microsoft Visual Studio\Installer\vswhere.exe"
  if(Test-Path $p){ return $p }
  return $null
}
$vw=Find-VsWhere; $vs=$null
if($vw){
  $vs=& $vw -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
  if(-not $vs){ $vs=& $vw -latest -products * -property installationPath }
}
if(-not $vs){ throw "No MSVC toolchain available on this runner" }
Write-Host "Using MSVC: $vs"
$suffix = if($Arch -eq "x86"){"32"}else{"64"}
$vcvars=Join-Path $vs "VC\Auxiliary\Build\vcvars$suffix.bat"
if(-not (Test-Path $vcvars)){ throw "vcvars not found: $vcvars" }
$gen = if(Get-Command ninja -ErrorAction SilentlyContinue){"Ninja"}else{"NMake Makefiles"}
Write-Host "CMake generator: $gen (arch=$Arch)"
$out=Join-Path (Get-Location) $BuildDir
$bat=Join-Path $env:TEMP "vemu_build.bat"
$content = @"
@echo off
call "$vcvars" >nul
if errorlevel 1 exit /b 1
cmake -S . -B "$out" -G "$gen" -DCMAKE_BUILD_TYPE=Release
if errorlevel 1 exit /b 1
cmake --build "$out" --config Release --verbose
if errorlevel 1 exit /b 1
"@
Set-Content -Path $bat -Value $content -Encoding ASCII
& cmd /c $bat
if($LASTEXITCODE -ne 0){ throw "Build failed (exit $LASTEXITCODE)" }
$exe = Get-ChildItem -Path $out -Recurse -Filter VEmulator.exe -File -ErrorAction SilentlyContinue | Select-Object -First 1
if(-not $exe){
  Write-Host "---- files produced in $out ----"
  Get-ChildItem -Path $out -Recurse -File -ErrorAction SilentlyContinue |
    Select-Object -First 300 | ForEach-Object { Write-Host $_.FullName }
  throw "Build reported success but VEmulator.exe was not produced"
}
Write-Host "EXE OK: $($exe.FullName)"
