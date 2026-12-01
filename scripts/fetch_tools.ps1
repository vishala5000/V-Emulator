param([string]$Stage="stage/VEmulator-Portable",[string]$PtVersion="34.0.3")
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
$bin=Join-Path $root "$Stage/bin"
$ok=$false
foreach($v in @($ver,"v3.1","v2.7","v2.4")){ try{ Fetch-Scrcpy "win32" $v $bin; $ok=$true; break }catch{ Write-Host "win32 $v failed" } }
if(-not $ok){ throw "scrcpy win32 download failed" }
try{ Fetch-Scrcpy "win32" "v1.25" (Join-Path $bin "legacy") }catch{ Write-Host "legacy win32 unavailable" }

# ---- PINNED Google platform-tools ----
$pz=Join-Path $tmp "pt.zip"; $got=$false
foreach($u in @("https://dl.google.com/android/repository/platform-tools_r$PtVersion-windows.zip",
                "https://dl.google.com/android/repository/platform-tools-latest-windows.zip")){
  try{ Invoke-WebRequest $u -OutFile $pz -TimeoutSec 600; $got=$true; Write-Host "platform-tools <- $u"; break }
  catch{ Write-Host "unavailable: $u" }
}
if(-not $got){ throw "platform-tools download failed" }
Expand-Archive $pz -DestinationPath (Join-Path $tmp "pt") -Force
$pt=Join-Path $tmp "pt/platform-tools"
Copy-Item $pt (Join-Path $bin "platform-tools") -Recurse -Force
# one single adb version everywhere: app + modern scrcpy + legacy scrcpy
foreach($f in @("adb.exe","AdbWinApi.dll","AdbWinUsbApi.dll")){
  if(Test-Path (Join-Path $pt $f)){
    Copy-Item (Join-Path $pt $f) $bin -Force
    if(Test-Path (Join-Path $bin "legacy")){ Copy-Item (Join-Path $pt $f) (Join-Path $bin "legacy") -Force }
  }
}
foreach($n in @("adb.exe","scrcpy.exe","scrcpy-server")){ if(-not (Test-Path (Join-Path $bin $n))){ throw "$n missing in $bin" } }
$vo = & (Join-Path $bin "adb.exe") version
$vo | ForEach-Object { Write-Host $_ }
if((($vo -join "`n")) -notmatch [regex]::Escape($PtVersion)){ throw "Bundled adb is NOT $PtVersion" }
Write-Host "PINNED platform-tools $PtVersion bundled (app + scrcpy + legacy)"
