param([string]$Stage="stage",[string]$Out="dist")
$ErrorActionPreference="Stop"
New-Item -ItemType Directory -Force -Path $Out,(Join-Path $Stage "assets") | Out-Null
if(-not (Test-Path "build64/Release/VEmulator.exe")){ throw "x64 exe missing" }
Copy-Item "build64/Release/VEmulator.exe" (Join-Path $Stage "VEmulator.exe") -Force
if(Test-Path "build32/Release/VEmulator.exe"){ Copy-Item "build32/Release/VEmulator.exe" (Join-Path $Stage "VEmulator-x86.exe") -Force }
Copy-Item "assets/logo.png","assets/vemulator.ico" (Join-Path $Stage "assets") -Force
Copy-Item "README.md","THIRD_PARTY_NOTICES.md","Run.bat" $Stage -Force
$zip=Join-Path $Out "VEmulator-windows.zip"
if(Test-Path $zip){ Remove-Item $zip -Force }
Compress-Archive -Path (Join-Path $Stage "*") -DestinationPath $zip -CompressionLevel Optimal
Write-Host "packaged $zip"
