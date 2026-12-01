param([string]$Stage="stage/App")
$ErrorActionPreference="Stop"; $ProgressPreference="SilentlyContinue"
$root=(Get-Location).Path
$tmp=Join-Path $root "_tools"; New-Item -ItemType Directory -Force -Path $tmp | Out-Null
$h=@{"User-Agent"="VEmuCI"}; if($env:GH_TOKEN){$h["Authorization"]="Bearer $env:GH_TOKEN"}
$ver=$null
try{ $rel=Invoke-RestMethod "https://api.github.com/repos/Genymobile/scrcpy/releases/latest" -Headers $h -TimeoutSec 60; $ver=$rel.tag_name }catch{}
if(-not $ver){ $ver="v3.1" }
function Fetch-Scrcpy([string]$arch,[string]$v,[string]$dest){
  $name="scrcpy-$arch-$v.zip"; $z=Join-Path $tmp $name
  Invoke-WebRequest "https://github.com/Genymobile/scrcpy/releases/download/$v/$name" -OutFile $z -TimeoutSec 600
  $ex=Join-Path $tmp ("x_"+$arch+"_"+$v)
  Expand-Archive $z -DestinationPath $ex -Force
  $in=Get-ChildItem $ex -Directory | Select-Object -First 1
  $src=if($in){$in.FullName}else{$ex}
  New-Item -ItemType Directory -Force -Path $dest | Out-Null
  Copy-Item (Join-Path $src "*") $dest -Recurse -Force
  Write-Host "scrcpy $arch $v -> $dest"
}
$b64=Join-Path $root "$Stage/bin"; $b32=Join-Path $root "$Stage/bin32"
$ok=$false
foreach($v in @($ver,"v3.1","v2.7","v2.4")){ try{ Fetch-Scrcpy "win64" $v $b64; $ok=$true; break }catch{ Write-Host "win64 $v failed" } }
if(-not $ok){ throw "scrcpy win64 download failed" }
$ok32=$false
foreach($v in @($ver,"v3.1","v2.7","v2.4")){ try{ Fetch-Scrcpy "win32" $v $b32; $ok32=$true; break }catch{ Write-Host "win32 $v failed" } }
if(-not $ok32){ Copy-Item $b64 $b32 -Recurse -Force; Write-Host "win32 build unavailable - copied win64 into bin32" }
foreach($p in @(@("win64",$b64),@("win32",$b32))){
  try{ Fetch-Scrcpy $p[0] "v1.25" (Join-Path $p[1] "legacy") }catch{ Write-Host "legacy $($p[0]) unavailable" } }
$pz=Join-Path $tmp "pt.zip"
Invoke-WebRequest "https://dl.google.com/android/repository/platform-tools-latest-windows.zip" -OutFile $pz -TimeoutSec 600
Expand-Archive $pz -DestinationPath (Join-Path $tmp "pt") -Force
$pt=Join-Path $tmp "pt/platform-tools"
foreach($b in @($b64,$b32)){
  Copy-Item $pt (Join-Path $b "platform-tools") -Recurse -Force
  foreach($f in @("adb.exe","AdbWinApi.dll","AdbWinUsbApi.dll")){ if(Test-Path (Join-Path $pt $f)){ Copy-Item (Join-Path $pt $f) $b -Force } }
  foreach($n in @("adb.exe","scrcpy.exe","scrcpy-server")){ if(-not (Test-Path (Join-Path $b $n))){ throw "$n missing in $b" } }
}
& (Join-Path $b64 "adb.exe") version
Write-Host "Bundled: full platform-tools + scrcpy modern/legacy for x64 and x86"
