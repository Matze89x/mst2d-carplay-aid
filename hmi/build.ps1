param([Parameter(Mandatory=$true)][string]$MibHmi,[string]$JdkBin)
$ErrorActionPreference='Stop'
if(-not $JdkBin){$JdkBin=Split-Path (Get-Command javac).Source}
$root=Split-Path -Parent $MyInvocation.MyCommand.Path
$out=Join-Path $root 'build'
if(Test-Path -LiteralPath $out){Remove-Item -LiteralPath $out -Recurse -Force}
New-Item -ItemType Directory -Path (Join-Path $out 'classes') | Out-Null
$sources=Get-ChildItem -LiteralPath (Join-Path $root 'src\mst2\eu\cluster') -Filter '*.java' | ForEach-Object FullName
$sources+=Get-ChildItem -LiteralPath (Join-Path $root '..\third_party\tetesh-mod-menu\src\mst2\eu\menu') -Filter '*.java' | ForEach-Object FullName
& (Join-Path $JdkBin 'javac.exe') -source 1.3 -target 1.3 -nowarn -encoding UTF-8 -cp $MibHmi -d (Join-Path $out 'classes') $sources
if($LASTEXITCODE){throw 'javac failed'}
$egg=Join-Path $root 'egg'
if((Test-Path -LiteralPath (Join-Path $egg 'radio.bin')) -and (Test-Path -LiteralPath (Join-Path $egg 'cluster.bin'))){   # the hidden page of the menu, see build.sh
  $to=Join-Path $out 'classes\mst2\eu\cluster\egg'
  New-Item -ItemType Directory -Path $to | Out-Null
  Copy-Item -LiteralPath (Join-Path $egg 'radio.bin'),(Join-Path $egg 'cluster.bin') -Destination $to
}
& (Join-Path $JdkBin 'jar.exe') cfm (Join-Path $out 'mst2-eu-rgi-hmi.jar') (Join-Path $root 'manifest.mf') -C (Join-Path $out 'classes') .
if($LASTEXITCODE){throw 'jar failed'}
Write-Output (Join-Path $out 'mst2-eu-rgi-hmi.jar')
