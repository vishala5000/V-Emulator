param([string]$Stage="stage/VEmulator-Portable")
$ErrorActionPreference="Stop"; $ProgressPreference="SilentlyContinue"
$root=(Get-Location).Path
$tmp=Join-Path $root "_tools"; New-Item -ItemType Directory -Force -Path $tmp | Out-Null
$h=@{"User-Agent"="VEmuCI"}; if($env:GH_TOKEN){$h["Authorization"]="Bearer $env:GH_TOKEN"}
$latest=$null
try{ $rel=Invoke-RestMethod "https://api.github.com/repos/Genymobile/scrcpy/releases/latest" -Headers $h -TimeoutSec 60; $latest=$rel.tag_name }catch{}
if(-not $latest){ $latest="v3.1" }

function Get-Scrcpy([string[]]$tags,[string]$dest){
  foreach($tag in $tags){
    $name="scrcpy-win32-$tag.zip"; $z=Join-Path $tmp $name
    try{
      if(-not (Test-Path $z)){ Invoke-WebRequest "https://github.com/Genymobile/scrcpy/releases/download/$tag/$name" -OutFile $z -TimeoutSec 600 }
      $ex=Join-Path $tmp ("sx_"+$tag)
      if(-not (Test-Path $ex)){ Expand-Archive $z -DestinationPath $ex -Force }
      $in=Get-ChildItem $ex -Directory | Select-Object -First 1
      $src=if($in){$in.FullName}else{$ex}
      New-Item -ItemType Directory -Force -Path $dest | Out-Null
      Copy-Item (Join-Path $src "*") $dest -Recurse -Force
      Write-Host "scrcpy $tag -> $dest"; return
    }catch{ Write-Host "scrcpy $tag unavailable" }
  }
  throw "no scrcpy version downloadable for $dest"
}
function Get-PT([string[]]$vers,[string]$dest){
  foreach($v in $vers){
    $u = if($v -eq "latest"){"https://dl.google.com/android/repository/platform-tools-latest-windows.zip"}
         else{"https://dl.google.com/android/repository/platform-tools_r$v-windows.zip"}
    try{
      $fn=[IO.Path]::GetFileNameWithoutExtension($u)
      $z=Join-Path $tmp ($fn+".zip")
      Invoke-WebRequest $u -OutFile $z -TimeoutSec 600
      $ex=Join-Path $tmp ("ptx_"+$fn)
      if(Test-Path $ex){ Remove-Item $ex -Recurse -Force }
      Expand-Archive $z -DestinationPath $ex -Force
      $pt=Join-Path $ex "platform-tools"
      New-Item -ItemType Directory -Force -Path $dest | Out-Null
      $dst=Join-Path $dest "platform-tools"
      if(Test-Path $dst){ Remove-Item $dst -Recurse -Force }
      Copy-Item $pt $dst -Recurse -Force
      foreach($f in @("adb.exe","AdbWinApi.dll","AdbWinUsbApi.dll")){
        if(Test-Path (Join-Path $pt $f)){ Copy-Item (Join-Path $pt $f) $dest -Force } }
      Write-Host "platform-tools $v -> $dest"; return
    }catch{ Write-Host "platform-tools $v unavailable" }
  }
  throw "no platform-tools downloadable for $dest"
}

$bin=Join-Path $root "$Stage/bin"
$p10=Join-Path $bin "win10"; $p8=Join-Path $bin "win8"; $p7=Join-Path $bin "win7"
Get-Scrcpy @($latest,"v3.1","v2.7")        $p10
Get-Scrcpy @("v2.4","v2.0","v1.25")        $p8
Get-Scrcpy @("v1.25","v1.24","v1.21")      $p7
Get-PT @("latest","35.0.2","34.0.3")       $p10
Get-PT @("34.0.3","33.0.3")                $p8
Get-PT @("33.0.3","31.0.3","30.0.5")       $p7
foreach($p in @($p10,$p8,$p7)){
  foreach($n in @("adb.exe","scrcpy.exe","scrcpy-server","platform-tools")){
    if(-not (Test-Path (Join-Path $p $n))){ throw "$n missing in $p" } }
  Write-Host "==== $p"
  & (Join-Path $p "adb.exe") version | ForEach-Object { Write-Host $_ }
}
Write-Host "Bundled 3 auto-selecting profiles: win10 / win8 / win7"
