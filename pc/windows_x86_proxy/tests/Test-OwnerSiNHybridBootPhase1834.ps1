<#
Phase1834 original-free Windows launcher integration tests.
Creates fake GameInfo/EXE and synthetic local staging/launch command stubs.
NEVER runs an executable, copies a retail DLL, or launches a game.
#>
[CmdletBinding()]
param()
$ErrorActionPreference='Stop'
Set-StrictMode -Version Latest

function Assert-True([bool]$condition,[string]$message) {
  if (-not $condition) { throw "Phase1834 FAIL: $message" }
}
function Expect-Error([scriptblock]$block,[string]$match) {
  $errorText=$null
  try {
    & $block | Out-Null
  } catch {
    $errorText=$_.Exception.Message
  }
  Assert-True (-not [string]::IsNullOrWhiteSpace($errorText)) 'Expected launcher to reject invalid input'
  Assert-True ($errorText.Contains($match)) ("Wrong rejection: "+$errorText)
}
function Reset-Events([string]$events,[string]$record) {
  [System.IO.File]::WriteAllText($events,'')
  if (Test-Path -LiteralPath $record) { Remove-Item -LiteralPath $record -Force }
}
function Read-Events([string]$events) {
  return @(Get-Content -LiteralPath $events | Where-Object { -not [string]::IsNullOrWhiteSpace($_) })
}

$source=Join-Path $PSScriptRoot '../Invoke-OwnerSiNHybridBootPhase1831.ps1'
if (!(Test-Path -LiteralPath $source -PathType Leaf)) {
  throw 'Missing real owner launcher for Phase1834 mock integration test'
}
$scratch=Join-Path ([System.IO.Path]::GetTempPath()) ('sin-phase1834-'+[guid]::NewGuid().ToString('N'))
$shim=Join-Path $scratch 'shim'
$gameRoot=Join-Path $scratch 'Owner Copy'
$gameBin=Join-Path $gameRoot 'SE1/bin'
$proxyBin=Join-Path $scratch 'Proxy Build/bin/Release'
$gameExe=Join-Path $gameRoot 'Test Game.exe'
$gameInfo=Join-Path $gameRoot 'SE1/GameInfo.txt'
$eventFile=Join-Path $scratch 'events.txt'
$launchFile=Join-Path $scratch 'launch.json'
$oldEvents=[Environment]::GetEnvironmentVariable('SIN_PHASE1834_TEST_EVENTS','Process')
$oldRecord=[Environment]::GetEnvironmentVariable('SIN_PHASE1834_TEST_LAUNCH','Process')
$oldStaged=[Environment]::GetEnvironmentVariable('SIN_PHASE1834_MOCK_STAGED','Process')
try {
  foreach($dir in @($shim,$gameBin,$proxyBin)) {
    [void](New-Item -ItemType Directory -Force -Path $dir)
  }
  Set-Content -LiteralPath $gameExe -Value 'test-only placeholder, never executed' -Encoding utf8
  Copy-Item -LiteralPath $source -Destination (Join-Path $shim 'Invoke-OwnerSiNHybridBootPhase1831.ps1')
  $stager=@'
[CmdletBinding()]
param([string]$Action,[string]$GameBin,[string]$ProxyBin,[switch]$DisposableTestCopyConfirmed)
if ($Action -eq 'Check') {
  if ($env:SIN_PHASE1834_MOCK_STAGED -eq '1') {
    Write-Output 'STAGED: server.dll'
    Write-Output 'STAGED: client.dll'
  } else {
    Write-Output 'ORIGINAL: server.dll fake original'
    Write-Output 'ORIGINAL: client.dll fake original'
  }
  return
}
Add-Content -LiteralPath $env:SIN_PHASE1834_TEST_EVENTS -Value $Action
Write-Output ("MOCK_STAGE_ACTION: "+$Action)
'@
  $fakeLauncher=@'
[CmdletBinding()]
param(
  [string]$GameBin,[string]$GameExecutable,[string]$GameArguments,
  [switch]$DisposableTestCopyConfirmed,[switch]$InitWitness,
  [switch]$RecompileClientSlot29,[switch]$RecompileClientGetAllClasses,[switch]$RecompileServerGetAllClasses,[switch]$RecompileServerTickInterval,[switch]$RecompileServerIsRestoring,[switch]$CaptureClassRegistry,[switch]$BuildOwnedClassDescriptors,[switch]$BuildOwnedNetworkTableRoots,[switch]$CaptureOwnedNetworkProperties,[switch]$PublishClientClassList,[switch]$PublishServerClassList,[switch]$MirrorServerClassIds,[switch]$ObservePostAssignmentServerClassIds,[switch]$ObserveEngineModules,[int]$BootObservationSeconds
)
[pscustomobject]@{
  GameBin=$GameBin
  GameExecutable=$GameExecutable
  GameArguments=$GameArguments
  DisposableTestCopyConfirmed=[bool]$DisposableTestCopyConfirmed
  InitWitness=[bool]$InitWitness
  RecompileClientSlot29=[bool]$RecompileClientSlot29
  RecompileClientGetAllClasses=[bool]$RecompileClientGetAllClasses
  RecompileServerGetAllClasses=[bool]$RecompileServerGetAllClasses
  RecompileServerTickInterval=[bool]$RecompileServerTickInterval
  RecompileServerIsRestoring=[bool]$RecompileServerIsRestoring
  CaptureClassRegistry=[bool]$CaptureClassRegistry
  BuildOwnedClassDescriptors=[bool]$BuildOwnedClassDescriptors
  BuildOwnedNetworkTableRoots=[bool]$BuildOwnedNetworkTableRoots
  CaptureOwnedNetworkProperties=[bool]$CaptureOwnedNetworkProperties
  PublishClientClassList=[bool]$PublishClientClassList
  PublishServerClassList=[bool]$PublishServerClassList
  MirrorServerClassIds=[bool]$MirrorServerClassIds
  ObservePostAssignmentServerClassIds=[bool]$ObservePostAssignmentServerClassIds
  ObserveEngineModules=[bool]$ObserveEngineModules
  BootObservationSeconds=$BootObservationSeconds
} | ConvertTo-Json -Compress | Set-Content -LiteralPath $env:SIN_PHASE1834_TEST_LAUNCH -Encoding utf8
Write-Output 'MOCK_LAUNCH_ONLY: original game executable never invoked'
'@
  Set-Content -LiteralPath (Join-Path $shim 'Prepare-SiNWin32ProxyTest.ps1') -Value $stager -Encoding utf8
  Set-Content -LiteralPath (Join-Path $shim 'Invoke-OwnerSiNStartupTrace.ps1') -Value $fakeLauncher -Encoding utf8
  $launcher=Join-Path $shim 'Invoke-OwnerSiNHybridBootPhase1831.ps1'
  [Environment]::SetEnvironmentVariable('SIN_PHASE1834_TEST_EVENTS',$eventFile,'Process')
  [Environment]::SetEnvironmentVariable('SIN_PHASE1834_TEST_LAUNCH',$launchFile,'Process')
  [Environment]::SetEnvironmentVariable('SIN_PHASE1834_MOCK_STAGED','0','Process')

  # Plain original-style KeyValues: -game must survive all the way
  # to Invoke-OwnerSiNStartupTrace, not just be calculated locally.
  Set-Content -LiteralPath $gameInfo -Encoding utf8 -Value @'
"GameInfo"
{
  game "SiN Episodes"
  FileSystem
  {
    SteamAppId 1300  // Original GameInfo includes an inline app mount comment
    SearchPaths
    {
      Game |gameinfo_path|.
      Game SE1
    }
  }
}
'@
  Reset-Events $eventFile $launchFile
  $output=@(& $launcher -GameBin $gameBin -GameExecutable $gameExe -ProxyBin $proxyBin -GameArguments '-novid -console' -UseGameInfoFromGameBin -InitWitness -ObserveEngineModules -BootObservationSeconds 3 -DisposableTestCopyConfirmed)
  Assert-True (Test-Path -LiteralPath $launchFile) 'GameInfo mode did not reach mock launch'
  $record=Get-Content -LiteralPath $launchFile -Raw | ConvertFrom-Json
  $expected=('-game "{0}" -novid -console' -f (Split-Path -Parent $gameBin))
  Assert-True ($record.GameArguments -ceq $expected) 'Computed GameInfo -game arguments were lost or reordered'
  Assert-True ($record.InitWitness -and $record.ObserveEngineModules -and $record.DisposableTestCopyConfirmed) 'Opt-in observability parameters were lost'
  Assert-True (!$record.PublishClientClassList -and !$record.PublishServerClassList -and !$record.MirrorServerClassIds -and !$record.CaptureOwnedNetworkProperties) 'Publication, ID mirror and prop capture must be off by default'
  Assert-True (!$record.RecompileServerIsRestoring) 'Restoring method must be off by default'
  Assert-True ($record.BootObservationSeconds -eq 3) 'Observation duration was lost'
  $changes=@(Read-Events $eventFile)
  Assert-True ($changes.Count -eq 1 -and $changes[0] -eq 'Install') 'Default boot must stage once and never auto-restore'
  Assert-True ((@($output | Where-Object { $_ -like 'PHASE1831_GAMEINFO_OK:*' })).Count -eq 1) 'Positive GameInfo verdict missing'

  # Double-quoted KeyValues variant is permitted, with identical behavior.
  Set-Content -LiteralPath $gameInfo -Encoding utf8 -Value @'
"GameInfo"
{
  "SteamAppId" "1300"
  "SearchPaths" {
    "Game" "SE1"
  }
}
'@
  Reset-Events $eventFile $launchFile
  & $launcher -GameBin $gameBin -GameExecutable $gameExe -ProxyBin $proxyBin -UseGameInfoFromGameBin -DisposableTestCopyConfirmed | Out-Null
  Assert-True (Test-Path -LiteralPath $launchFile) 'Quoted GameInfo should be accepted'
  $record=Get-Content -LiteralPath $launchFile -Raw | ConvertFrom-Json
  Assert-True ($record.GameArguments -ceq ('-game "{0}"' -f (Split-Path -Parent $gameBin))) 'Quoted GameInfo generated incorrect -game argument'

  # Phase1835 original-free opt-in slot29 mode: the staging wrapper must
  # forward the opt-in only together with the original-SHA Init witness.
  Reset-Events $eventFile $launchFile
  & $launcher -GameBin $gameBin -GameExecutable $gameExe -ProxyBin $proxyBin -InitWitness -RecompileClientSlot29 -DisposableTestCopyConfirmed | Out-Null
  $record=Get-Content -LiteralPath $launchFile -Raw | ConvertFrom-Json
  Assert-True ($record.RecompileClientSlot29 -and $record.InitWitness) 'Client slot29 opt-in was not passed to engine launcher'
  Reset-Events $eventFile $launchFile
  Expect-Error {
    & $launcher -GameBin $gameBin -GameExecutable $gameExe -ProxyBin $proxyBin -RecompileClientSlot29 -DisposableTestCopyConfirmed
  } 'requires InitWitness'
  Assert-True ((@(Read-Events $eventFile)).Count -eq 0 -and !(Test-Path -LiteralPath $launchFile)) 'Unsafe slot29 opt-in bypassed pre-staging rejection'

  # Phase1836 source-authenticated GetAllClasses can be requested with
  # Phase1835 GetSpriteSize; the owner wrapper must retain both flags
  # and refuse execution before staging when InitWitness is absent.
  Reset-Events $eventFile $launchFile
  & $launcher -GameBin $gameBin -GameExecutable $gameExe -ProxyBin $proxyBin -InitWitness -RecompileClientSlot29 -RecompileClientGetAllClasses -DisposableTestCopyConfirmed | Out-Null
  $record=Get-Content -LiteralPath $launchFile -Raw | ConvertFrom-Json
  Assert-True ($record.InitWitness -and $record.RecompileClientSlot29 -and $record.RecompileClientGetAllClasses) 'Both independent client method opt-ins must propagate'
  Reset-Events $eventFile $launchFile
  Expect-Error {
    & $launcher -GameBin $gameBin -GameExecutable $gameExe -ProxyBin $proxyBin -RecompileClientGetAllClasses -DisposableTestCopyConfirmed
  } 'requires InitWitness'
  Assert-True ((@(Read-Events $eventFile)).Count -eq 0 -and !(Test-Path -LiteralPath $launchFile)) 'Unsafe GetAllClasses opt-in bypassed pre-staging refusal'

  # Phase1837: simultaneous client slot5+29 and server slot10 opt-ins
  # must survive the owner-wrapper handoff. A slot10-only opt-in
  # without original-SHA Init witness must fail before staging.
  Reset-Events $eventFile $launchFile
  & $launcher -GameBin $gameBin -GameExecutable $gameExe -ProxyBin $proxyBin -InitWitness -RecompileClientSlot29 -RecompileClientGetAllClasses -RecompileServerGetAllClasses -DisposableTestCopyConfirmed | Out-Null
  $record=Get-Content -LiteralPath $launchFile -Raw | ConvertFrom-Json
  Assert-True ($record.InitWitness -and $record.RecompileClientSlot29 -and $record.RecompileClientGetAllClasses -and $record.RecompileServerGetAllClasses) 'Native client and server getter flags were lost'
  Reset-Events $eventFile $launchFile
  Expect-Error {
    & $launcher -GameBin $gameBin -GameExecutable $gameExe -ProxyBin $proxyBin -RecompileServerGetAllClasses -DisposableTestCopyConfirmed
  } 'requires InitWitness'
  Assert-True ((@(Read-Events $eventFile)).Count -eq 0 -and !(Test-Path -LiteralPath $launchFile)) 'Unsafe server getter opt-in bypassed pre-staging rejection'

  # Phase1838: precise -tickrate source ABI opt-in cannot be staged
  # without original-SHA Init witness. Combined client and server flags
  # must survive the owner wrapper to the real engine trace collector.
  Reset-Events $eventFile $launchFile
  & $launcher -GameBin $gameBin -GameExecutable $gameExe -ProxyBin $proxyBin -InitWitness -RecompileClientSlot29 -RecompileClientGetAllClasses -RecompileServerGetAllClasses -RecompileServerTickInterval -DisposableTestCopyConfirmed | Out-Null
  $record=Get-Content -LiteralPath $launchFile -Raw | ConvertFrom-Json
  Assert-True ($record.InitWitness -and $record.RecompileClientSlot29 -and $record.RecompileClientGetAllClasses -and $record.RecompileServerGetAllClasses -and $record.RecompileServerTickInterval) 'Native original server tick interval flag was lost in owner wrapper'
  Reset-Events $eventFile $launchFile
  Expect-Error {
    & $launcher -GameBin $gameBin -GameExecutable $gameExe -ProxyBin $proxyBin -RecompileServerTickInterval -DisposableTestCopyConfirmed
  } 'requires InitWitness'
  Assert-True ((@(Read-Events $eventFile)).Count -eq 0 -and !(Test-Path -LiteralPath $launchFile)) 'Unsafe tick interval opt-in staged before original authentication'

  # Phase1856: forward the existing opt-in, but reject before Install
  # when InitWitness is absent. Mock launch only, no original game.
  Reset-Events $eventFile $launchFile
  & $launcher -GameBin $gameBin -GameExecutable $gameExe -ProxyBin $proxyBin -InitWitness -RecompileServerIsRestoring -DisposableTestCopyConfirmed | Out-Null
  $record=Get-Content -LiteralPath $launchFile -Raw | ConvertFrom-Json
  Assert-True ($record.InitWitness -and $record.RecompileServerIsRestoring) 'Phase1856 restoring option lost'
  Assert-True (!$record.RecompileServerTickInterval -and !$record.RecompileClientSlot29 -and !$record.PublishClientClassList -and !$record.PublishServerClassList) 'Restoring-only request enabled unrelated options'
  $changes=@(Read-Events $eventFile)
  Assert-True ($changes.Count -eq 1 -and $changes[0] -eq 'Install') 'Restoring opt-in did not stage exactly once'
  Reset-Events $eventFile $launchFile
  Expect-Error {
    & $launcher -GameBin $gameBin -GameExecutable $gameExe -ProxyBin $proxyBin -RecompileServerIsRestoring -DisposableTestCopyConfirmed
  } 'requires InitWitness'
  Assert-True ((@(Read-Events $eventFile)).Count -eq 0 -and !(Test-Path -LiteralPath $launchFile)) 'Unsafe restoring opt-in staged before authentication prerequisite'

  # Phase1839 class registry snapshot is read-only and requires BOTH
  # class getter opt-ins plus InitWitness before staging any game DLL.
  Reset-Events $eventFile $launchFile
  & $launcher -GameBin $gameBin -GameExecutable $gameExe -ProxyBin $proxyBin -InitWitness -RecompileClientSlot29 -RecompileClientGetAllClasses -RecompileServerGetAllClasses -RecompileServerTickInterval -CaptureClassRegistry -DisposableTestCopyConfirmed | Out-Null
  $record=Get-Content -LiteralPath $launchFile -Raw | ConvertFrom-Json
  Assert-True ($record.InitWitness -and $record.RecompileClientSlot29 -and $record.RecompileClientGetAllClasses -and $record.RecompileServerGetAllClasses -and $record.RecompileServerTickInterval -and $record.CaptureClassRegistry) 'Phase1839 owned metadata snapshot opt-in was not forwarded'
  Reset-Events $eventFile $launchFile
  Expect-Error {
    & $launcher -GameBin $gameBin -GameExecutable $gameExe -ProxyBin $proxyBin -CaptureClassRegistry -DisposableTestCopyConfirmed
  } 'requires InitWitness'
  Assert-True ((@(Read-Events $eventFile)).Count -eq 0 -and !(Test-Path -LiteralPath $launchFile)) 'Phase1839 owner snapshot bypassed pre-staging rejection without Init'
  Reset-Events $eventFile $launchFile
  Expect-Error {
    & $launcher -GameBin $gameBin -GameExecutable $gameExe -ProxyBin $proxyBin -CaptureClassRegistry -InitWitness -RecompileClientGetAllClasses -DisposableTestCopyConfirmed
  } 'requires InitWitness'
  Assert-True ((@(Read-Events $eventFile)).Count -eq 0 -and !(Test-Path -LiteralPath $launchFile)) 'Phase1839 owner snapshot accepted missing server source getter'
  Reset-Events $eventFile $launchFile
  Expect-Error {
    & $launcher -GameBin $gameBin -GameExecutable $gameExe -ProxyBin $proxyBin -CaptureClassRegistry -InitWitness -RecompileServerGetAllClasses -DisposableTestCopyConfirmed
  } 'requires InitWitness'
  Assert-True ((@(Read-Events $eventFile)).Count -eq 0 -and !(Test-Path -LiteralPath $launchFile)) 'Phase1839 owner snapshot accepted missing client source getter'

  # Phase1840: owner-only out-of-process read-only class-ID monitor.
  # The hybrid dispatcher must NOT stage anything unless the SHA
  # authenticated class census and module observation are selected.
  Reset-Events $eventFile $launchFile
  & $launcher -GameBin $gameBin -GameExecutable $gameExe -ProxyBin $proxyBin -InitWitness -RecompileClientGetAllClasses -RecompileServerGetAllClasses -CaptureClassRegistry -ObserveEngineModules -ObservePostAssignmentServerClassIds -DisposableTestCopyConfirmed | Out-Null
  $record=Get-Content -LiteralPath $launchFile -Raw | ConvertFrom-Json
  Assert-True ($record.InitWitness -and $record.CaptureClassRegistry -and $record.ObserveEngineModules -and $record.ObservePostAssignmentServerClassIds) 'Phase1840 server class-ID observer opt-in did not propagate'
  Reset-Events $eventFile $launchFile
  Expect-Error {
    & $launcher -GameBin $gameBin -GameExecutable $gameExe -ProxyBin $proxyBin -ObservePostAssignmentServerClassIds -DisposableTestCopyConfirmed
  } 'requires CaptureClassRegistry'
  Assert-True ((@(Read-Events $eventFile)).Count -eq 0 -and !(Test-Path -LiteralPath $launchFile)) 'Phase1840 observation bypassed pre-staging prerequisites'
  Reset-Events $eventFile $launchFile
  Expect-Error {
    & $launcher -GameBin $gameBin -GameExecutable $gameExe -ProxyBin $proxyBin -InitWitness -RecompileClientGetAllClasses -RecompileServerGetAllClasses -CaptureClassRegistry -ObservePostAssignmentServerClassIds -DisposableTestCopyConfirmed
  } 'requires CaptureClassRegistry'
  Assert-True ((@(Read-Events $eventFile)).Count -eq 0 -and !(Test-Path -LiteralPath $launchFile)) 'Phase1840 observation accepted missing module observation'

  # Phase1841: independently allocated ClientClass/ServerClass shapes
  # MUST only be allowed with both source-authenticated class getters
  # and source-name registry capture. Invalid combinations must never
  # stage or replace DLLs in the owner's game.
  Reset-Events $eventFile $launchFile
  & $launcher -GameBin $gameBin -GameExecutable $gameExe -ProxyBin $proxyBin -InitWitness -RecompileClientGetAllClasses -RecompileServerGetAllClasses -CaptureClassRegistry -BuildOwnedClassDescriptors -DisposableTestCopyConfirmed | Out-Null
  $record=Get-Content -LiteralPath $launchFile -Raw | ConvertFrom-Json
  Assert-True ($record.InitWitness -and $record.RecompileClientGetAllClasses -and $record.RecompileServerGetAllClasses -and $record.CaptureClassRegistry -and $record.BuildOwnedClassDescriptors) 'Phase1841 independent client/server descriptor opt-in not forwarded'
  Reset-Events $eventFile $launchFile
  Expect-Error {
    & $launcher -GameBin $gameBin -GameExecutable $gameExe -ProxyBin $proxyBin -BuildOwnedClassDescriptors -DisposableTestCopyConfirmed
  } 'requires CaptureClassRegistry'
  Assert-True ((@(Read-Events $eventFile)).Count -eq 0 -and !(Test-Path -LiteralPath $launchFile)) 'Phase1841 builder bypassed staging guard without registry snapshot'
  Reset-Events $eventFile $launchFile
  Expect-Error {
    & $launcher -GameBin $gameBin -GameExecutable $gameExe -ProxyBin $proxyBin -BuildOwnedClassDescriptors -CaptureClassRegistry -InitWitness -RecompileClientGetAllClasses -DisposableTestCopyConfirmed
  } 'requires InitWitness'
  Assert-True ((@(Read-Events $eventFile)).Count -eq 0 -and !(Test-Path -LiteralPath $launchFile)) 'Phase1841 builder accepted missing SHA-authenticated server getter'

  # Phase1842: source-root 20B header construction is never allowed
  # without previous Phase1841 independently-owned descriptors and
  # both authenticated original game class list getters.
  Reset-Events $eventFile $launchFile
  & $launcher -GameBin $gameBin -GameExecutable $gameExe -ProxyBin $proxyBin -InitWitness -RecompileClientGetAllClasses -RecompileServerGetAllClasses -CaptureClassRegistry -BuildOwnedClassDescriptors -BuildOwnedNetworkTableRoots -DisposableTestCopyConfirmed | Out-Null
  $record=Get-Content -LiteralPath $launchFile -Raw | ConvertFrom-Json
  Assert-True ($record.InitWitness -and $record.CaptureClassRegistry -and $record.BuildOwnedClassDescriptors -and $record.BuildOwnedNetworkTableRoots) 'Phase1842 source table-root headers opt-in not forwarded'
  Reset-Events $eventFile $launchFile
  Expect-Error {
    & $launcher -GameBin $gameBin -GameExecutable $gameExe -ProxyBin $proxyBin -BuildOwnedNetworkTableRoots -DisposableTestCopyConfirmed
  } 'requires BuildOwnedClassDescriptors'
  Assert-True ((@(Read-Events $eventFile)).Count -eq 0 -and !(Test-Path -LiteralPath $launchFile)) 'Phase1842 owner table root accepted no stage guard'
  Reset-Events $eventFile $launchFile
  Expect-Error {
    & $launcher -GameBin $gameBin -GameExecutable $gameExe -ProxyBin $proxyBin -BuildOwnedNetworkTableRoots -BuildOwnedClassDescriptors -DisposableTestCopyConfirmed
  } 'requires CaptureClassRegistry'
  Assert-True ((@(Read-Events $eventFile)).Count -eq 0 -and !(Test-Path -LiteralPath $launchFile)) 'Phase1842 owner table root accepted no authenticated class source'

  # Phase1843: actual ENGINE-FACING 191-node registry is a distinct
  # aggressive opt-in and must preserve every dependency through the
  # hybrid launcher. Test against a fake executable, never original game.
  Reset-Events $eventFile $launchFile
  & $launcher -GameBin $gameBin -GameExecutable $gameExe -ProxyBin $proxyBin -InitWitness -RecompileClientGetAllClasses -RecompileServerGetAllClasses -CaptureClassRegistry -BuildOwnedClassDescriptors -BuildOwnedNetworkTableRoots -PublishClientClassList -DisposableTestCopyConfirmed | Out-Null
  $record=Get-Content -LiteralPath $launchFile -Raw | ConvertFrom-Json
  Assert-True ($record.PublishClientClassList -and $record.BuildOwnedNetworkTableRoots -and $record.BuildOwnedClassDescriptors -and $record.CaptureClassRegistry -and $record.InitWitness) 'Phase1843 full active publication opt-in not forwarded'
  Reset-Events $eventFile $launchFile
  Expect-Error {
    & $launcher -GameBin $gameBin -GameExecutable $gameExe -ProxyBin $proxyBin -PublishClientClassList -DisposableTestCopyConfirmed
  } 'requires BuildOwnedNetworkTableRoots'
  Assert-True ((@(Read-Events $eventFile)).Count -eq 0 -and !(Test-Path -LiteralPath $launchFile)) 'Phase1843 publication bypassed pre-staging dependency'

  # Phase1844: server independently opted-in; keep client publication OFF.
  Reset-Events $eventFile $launchFile
  & $launcher -GameBin $gameBin -GameExecutable $gameExe -ProxyBin $proxyBin -InitWitness -RecompileClientGetAllClasses -RecompileServerGetAllClasses -CaptureClassRegistry -BuildOwnedClassDescriptors -BuildOwnedNetworkTableRoots -PublishServerClassList -DisposableTestCopyConfirmed | Out-Null
  $record=Get-Content -LiteralPath $launchFile -Raw | ConvertFrom-Json
  Assert-True ($record.PublishServerClassList -and !$record.PublishClientClassList -and $record.BuildOwnedNetworkTableRoots -and $record.BuildOwnedClassDescriptors -and $record.CaptureClassRegistry -and $record.InitWitness) 'Phase1844 server-only class handoff opt-in not forwarded independently'
  Reset-Events $eventFile $launchFile
  & $launcher -GameBin $gameBin -GameExecutable $gameExe -ProxyBin $proxyBin -InitWitness -RecompileClientGetAllClasses -RecompileServerGetAllClasses -CaptureClassRegistry -BuildOwnedClassDescriptors -BuildOwnedNetworkTableRoots -PublishClientClassList -PublishServerClassList -DisposableTestCopyConfirmed | Out-Null
  $record=Get-Content -LiteralPath $launchFile -Raw | ConvertFrom-Json
  Assert-True ($record.PublishServerClassList -and $record.PublishClientClassList) 'Phase1844 combined active client/server handoff flags lost'
  Reset-Events $eventFile $launchFile
  Expect-Error {
    & $launcher -GameBin $gameBin -GameExecutable $gameExe -ProxyBin $proxyBin -PublishServerClassList -DisposableTestCopyConfirmed
  } 'requires BuildOwnedNetworkTableRoots'
  Assert-True ((@(Read-Events $eventFile)).Count -eq 0 -and !(Test-Path -LiteralPath $launchFile)) 'Phase1844 server publication bypassed pre-staging dependency'

  # Phase1845 mirror is a separate opt-in, requires BOTH source-authenticated
  # server class publication and all upstream snapshot/network-root options.
  Reset-Events $eventFile $launchFile
  & $launcher -GameBin $gameBin -GameExecutable $gameExe -ProxyBin $proxyBin -InitWitness -RecompileClientGetAllClasses -RecompileServerGetAllClasses -CaptureClassRegistry -BuildOwnedClassDescriptors -BuildOwnedNetworkTableRoots -PublishServerClassList -MirrorServerClassIds -DisposableTestCopyConfirmed | Out-Null
  $record=Get-Content -LiteralPath $launchFile -Raw | ConvertFrom-Json
  Assert-True ($record.PublishServerClassList -and $record.MirrorServerClassIds -and !$record.PublishClientClassList) 'Phase1845 server ID mirror not forwarded independently'
  Reset-Events $eventFile $launchFile
  Expect-Error {
    & $launcher -GameBin $gameBin -GameExecutable $gameExe -ProxyBin $proxyBin -MirrorServerClassIds -DisposableTestCopyConfirmed
  } 'requires PublishServerClassList'
  Assert-True ((@(Read-Events $eventFile)).Count -eq 0 -and !(Test-Path -LiteralPath $launchFile)) 'Phase1845 ID mirror bypassed source pre-staging dependency'
  Reset-Events $eventFile $launchFile
  & $launcher -GameBin $gameBin -GameExecutable $gameExe -ProxyBin $proxyBin -InitWitness -RecompileClientGetAllClasses -RecompileServerGetAllClasses -CaptureClassRegistry -BuildOwnedClassDescriptors -BuildOwnedNetworkTableRoots -PublishClientClassList -PublishServerClassList -MirrorServerClassIds -DisposableTestCopyConfirmed | Out-Null
  $record=Get-Content -LiteralPath $launchFile -Raw | ConvertFrom-Json
  Assert-True ($record.MirrorServerClassIds -and $record.PublishClientClassList -and $record.PublishServerClassList) 'Phase1845 combined client/server active modes lost compatibility mirror'

  # Phase1846: source read-only shallow property copies are PRIVATE and
  # separately opted-in; the existing ID mirror/publication remain unchanged.
  Reset-Events $eventFile $launchFile
  & $launcher -GameBin $gameBin -GameExecutable $gameExe -ProxyBin $proxyBin -InitWitness -RecompileClientGetAllClasses -RecompileServerGetAllClasses -CaptureClassRegistry -BuildOwnedClassDescriptors -BuildOwnedNetworkTableRoots -CaptureOwnedNetworkProperties -PublishClientClassList -PublishServerClassList -MirrorServerClassIds -DisposableTestCopyConfirmed | Out-Null
  $record=Get-Content -LiteralPath $launchFile -Raw | ConvertFrom-Json
  Assert-True ($record.CaptureOwnedNetworkProperties -and $record.MirrorServerClassIds -and $record.PublishClientClassList -and $record.PublishServerClassList) 'Phase1846 source property snapshot opt-in not forwarded alongside owner-good Phase1845'
  Reset-Events $eventFile $launchFile
  Expect-Error {
    & $launcher -GameBin $gameBin -GameExecutable $gameExe -ProxyBin $proxyBin -CaptureOwnedNetworkProperties -DisposableTestCopyConfirmed
  } 'requires BuildOwnedNetworkTableRoots'
  Assert-True ((@(Read-Events $eventFile)).Count -eq 0 -and !(Test-Path -LiteralPath $launchFile)) 'Phase1846 property capture bypassed source pre-staging dependency'

  # Invalid app ID MUST fail before the stager can modify any files.
  Set-Content -LiteralPath $gameInfo -Encoding utf8 -Value @'
SteamAppId 1301 // Comment containing 1300 cannot authorize another app
Game SE1
'@
  Reset-Events $eventFile $launchFile
  Expect-Error {
    & $launcher -GameBin $gameBin -GameExecutable $gameExe -ProxyBin $proxyBin -UseGameInfoFromGameBin -DisposableTestCopyConfirmed
  } 'does not match'
  Assert-True ((@(Read-Events $eventFile)).Count -eq 0 -and !(Test-Path -LiteralPath $launchFile)) 'Invalid GameInfo reached staging'

  # No GameInfo may be silently substituted for -UseGameInfoFromGameBin.
  Remove-Item -LiteralPath $gameInfo
  Reset-Events $eventFile $launchFile
  Expect-Error {
    & $launcher -GameBin $gameBin -GameExecutable $gameExe -ProxyBin $proxyBin -UseGameInfoFromGameBin -DisposableTestCopyConfirmed
  } 'not found'
  Assert-True ((@(Read-Events $eventFile)).Count -eq 0) 'Missing GameInfo reached staging'

  # Explicitly omitting GameInfo mode must preserve caller arguments.
  Reset-Events $eventFile $launchFile
  & $launcher -GameBin $gameBin -GameExecutable $gameExe -ProxyBin $proxyBin -GameArguments '-novid' -RestoreOnExitConfirmed -DisposableTestCopyConfirmed | Out-Null
  $record=Get-Content -LiteralPath $launchFile -Raw | ConvertFrom-Json
  Assert-True ($record.GameArguments -ceq '-novid') 'Non-GameInfo mode changed original arguments'
  $changes=@(Read-Events $eventFile)
  Assert-True ($changes.Count -eq 2 -and $changes[0] -eq 'Install' -and $changes[1] -eq 'Restore') 'Explicit restoration path not preserved'

  # A previous staged copy must fail closed with no new writes.
  Reset-Events $eventFile $launchFile
  [Environment]::SetEnvironmentVariable('SIN_PHASE1834_MOCK_STAGED','1','Process')
  Expect-Error {
    & $launcher -GameBin $gameBin -GameExecutable $gameExe -ProxyBin $proxyBin -DisposableTestCopyConfirmed
  } 'Expected two exact owner ORIGINAL DLL hashes'
  Assert-True ((@(Read-Events $eventFile)).Count -eq 0) 'Previously staged copy reached file mutation'
  [Environment]::SetEnvironmentVariable('SIN_PHASE1834_MOCK_STAGED','0','Process')

  # Refuse the unsafe same-directory proxy source before staging.
  Reset-Events $eventFile $launchFile
  Expect-Error {
    & $launcher -GameBin $gameBin -GameExecutable $gameExe -ProxyBin $gameBin -DisposableTestCopyConfirmed
  } 'ProxyBin must differ'
  Assert-True ((@(Read-Events $eventFile)).Count -eq 0) 'Same-directory proxy source reached staging'

  Write-Host 'PASS Phase1834 original-free Windows launcher: AST-valid executable flow, GameInfo propagation, fail-closed invalid cases, explicit restore only'
} finally {
  [Environment]::SetEnvironmentVariable('SIN_PHASE1834_TEST_EVENTS',$oldEvents,'Process')
  [Environment]::SetEnvironmentVariable('SIN_PHASE1834_TEST_LAUNCH',$oldRecord,'Process')
  [Environment]::SetEnvironmentVariable('SIN_PHASE1834_MOCK_STAGED',$oldStaged,'Process')
  if (Test-Path -LiteralPath $scratch) {
    Remove-Item -LiteralPath $scratch -Recurse -Force
  }
}
