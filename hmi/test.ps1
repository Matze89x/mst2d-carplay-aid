param([string]$JdkBin)
$ErrorActionPreference='Stop'
if(-not $JdkBin){$JdkBin=Split-Path (Get-Command javac).Source}
$root=Split-Path -Parent $MyInvocation.MyCommand.Path
$out=Join-Path $root 'build\test-classes'
if(Test-Path -LiteralPath $out){Remove-Item -LiteralPath $out -Recurse -Force}
New-Item -ItemType Directory -Path $out | Out-Null
$sources=@(
  (Join-Path $root 'test\de\vw\mib\asl\api\navbap\INavLaneGuidanceDataNavBap.java'),
  (Join-Path $root 'src\mst2\eu\cluster\Snapshot.java'),
  (Join-Path $root 'src\mst2\eu\cluster\LaneData.java'),
  (Join-Path $root 'src\mst2\eu\cluster\Maneuver.java'),
  (Join-Path $root 'src\mst2\eu\cluster\Guard.java'),
  (Join-Path $root 'src\mst2\eu\cluster\Stage.java'),
  (Join-Path $root 'src\mst2\eu\cluster\ClusterRules.java'),
  (Join-Path $root 'src\mst2\eu\cluster\StreamRecoveryLogic.java'),
  (Join-Path $root 'src\mst2\eu\cluster\CarrierState.java'),
  (Join-Path $root 'src\mst2\eu\cluster\MapSwitchRules.java'),
  (Join-Path $root 'src\mst2\eu\cluster\VideoLease.java'),
  (Join-Path $root 'src\mst2\eu\cluster\InstructionsFile.java'),
  (Join-Path $root 'src\mst2\eu\cluster\HmiTrace.java'),
  (Join-Path $root 'src\mst2\eu\cluster\ArrowChain.java'),
  (Join-Path $root 'src\mst2\eu\cluster\NowPlaying.java'),
  (Join-Path $root 'src\mst2\eu\cluster\TrackClock.java'),
  (Join-Path $root 'src\mst2\eu\cluster\ViewLog.java'),
  (Join-Path $root 'src\mst2\eu\cluster\PowerOff.java'),
  (Join-Path $root 'src\mst2\eu\cluster\LogSaver.java'),
  (Join-Path $root 'src\mst2\eu\cluster\EggShow.java'),
  (Join-Path $root '..\third_party\tetesh-mod-menu\src\mst2\eu\menu\MenuSettings.java'),
  (Join-Path $root '..\third_party\tetesh-mod-menu\src\mst2\eu\menu\MenuCatalog.java'),
  (Join-Path $root 'test\mst2\eu\menu\MenuSettingsCheck.java'),
  (Join-Path $root 'test\mst2\eu\cluster\NowPlayingCheck.java'),
  (Join-Path $root 'test\mst2\eu\cluster\DailyCheck.java'),
  (Join-Path $root 'test\mst2\eu\cluster\Check.java'),
  (Join-Path $root 'test\mst2\eu\cluster\ClusterCheck.java'),
  (Join-Path $root 'test\mst2\eu\cluster\ChainCheck.java')
)
& (Join-Path $JdkBin 'javac.exe') -source 1.3 -target 1.3 -nowarn -encoding UTF-8 -d $out $sources
if($LASTEXITCODE){throw 'javac failed'}
& (Join-Path $JdkBin 'java.exe') -cp $out mst2.eu.cluster.Check
if($LASTEXITCODE){throw 'HMI model checks failed'}
& (Join-Path $JdkBin 'java.exe') -cp $out mst2.eu.cluster.ClusterCheck
if($LASTEXITCODE){throw 'HMI cluster model checks failed'}
& (Join-Path $JdkBin 'java.exe') "-Djava.io.tmpdir=$out" -cp $out mst2.eu.cluster.ChainCheck
if($LASTEXITCODE){throw 'HMI arrow chain checks failed'}
& (Join-Path $JdkBin 'java.exe') -cp $out mst2.eu.cluster.NowPlayingCheck
if($LASTEXITCODE){throw 'HMI now playing checks failed'}
& (Join-Path $JdkBin 'java.exe') "-Djava.io.tmpdir=$out" -cp $out mst2.eu.cluster.DailyCheck
if($LASTEXITCODE){throw 'HMI daily use checks failed'}
& (Join-Path $JdkBin 'java.exe') "-Djava.io.tmpdir=$out" -cp $out mst2.eu.menu.MenuSettingsCheck
if($LASTEXITCODE){throw 'menu settings checks failed'}
